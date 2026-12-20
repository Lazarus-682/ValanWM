#include "ValanNetwork.hh"

#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/SimpleCommand.hh"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
#include <memory>

namespace {

unsigned long getColor(Display *dpy, Colormap cmap, const char *name,
                       unsigned long fallback) {
    XColor color, exact;

    if (XAllocNamedColor(dpy, cmap, name, &color, &exact))
        return color.pixel;

    return fallback;
}

void drawText(Display *dpy, Window win, GC gc, int x, int y, const char *text) {

    XDrawString(dpy, win, gc, x, y, text, std::strlen(text));
}

} // namespace

// Keeps asynchronous callback data valid even
// if the toolbar item has been destroyed.
struct ValanNetwork::AsyncState {
    ValanNetwork *owner;
};
struct ValanNetwork::ConnectivityState {
    ValanNetwork *owner;
};

struct ValanNetwork::ShutdownState {
    GMainContext *context;
    GCancellable *cancel;

    bool completed = false;
    bool success = false;
    const gint64 started = g_get_monotonic_time();

    GWeakRef watcher;

    ShutdownState(GMainContext *ctx,
                  GCancellable *cancellable)
        : context(ctx),
          cancel(cancellable) {

        g_weak_ref_init(&watcher, nullptr);
    }

    ~ShutdownState() {
        g_weak_ref_clear(&watcher);
    }

    ShutdownState(const ShutdownState &) = delete;
    ShutdownState &operator=(const ShutdownState &) = delete;
};

std::vector<std::unique_ptr<ValanNetwork::ShutdownState>>
    ValanNetwork::s_pending_shutdowns;

FbTk::Timer &ValanNetwork::shutdownTimer() {

    static FbTk::Timer timer;

    return timer;
}

void ValanNetwork::shutdownReady(
        GObject *source,
        GAsyncResult *result,
        gpointer data) {

    (void)source;

    auto *state =
        static_cast<ShutdownState *>(data);

    GError *error = nullptr;

    state->success =
        nm_client_wait_shutdown_finish(result, &error);

    state->completed = true;

    if (state->success) {

        std::fprintf(stderr,
            "ValanNetwork: shutdown completed\n");

    } else {

        std::fprintf(stderr,
            "ValanNetwork: shutdown failed: %s\n",
            error ? error->message : "unknown error");
    }

    if (error)
        g_error_free(error);
}

void ValanNetwork::processPending() {

        // Process pending events without blocking.
        for (int i = 0; i < 32; ++i) {
            for (auto &state : s_pending_shutdowns) {
            if (!g_main_context_iteration(
                    state->context, FALSE))
                break;
        }
    }

    auto it = s_pending_shutdowns.begin();

    while (it != s_pending_shutdowns.end()) {

        auto &state = *it;

        GObject *watcher = static_cast<GObject *>(
            g_weak_ref_get(&state->watcher));

        const bool watcher_alive = watcher != nullptr;

        if (watcher)
            g_object_unref(watcher);

        if (state->completed && !watcher_alive) {

            g_object_unref(state->cancel);
            g_main_context_unref(state->context);

            it = s_pending_shutdowns.erase(it);

        } else {

            ++it;
        }
    }

    if (!s_pending_shutdowns.empty()) {

        const gint64 now = g_get_monotonic_time();

        uint64_t interval = 1000000;

        for (const auto &state : s_pending_shutdowns) {

            if (now - state->started < 1000000) {
                interval = 25000;
                break;
            }
        }

        shutdownTimer().setTimeout(interval, true);

    } else {

        shutdownTimer().stop();
    }
}

void ValanNetwork::finishPending() {

    shutdownTimer().stop();

    const gint64 deadline =
        g_get_monotonic_time() + 250000;

    while (!s_pending_shutdowns.empty() &&
           g_get_monotonic_time() < deadline) {

        processPending();

        shutdownTimer().stop();

        if (!s_pending_shutdowns.empty())
            g_usleep(1000);
    }

    if (!s_pending_shutdowns.empty()) {

        // Preserve callback data until process termination.
        for (auto &state : s_pending_shutdowns)
            state.release();

        s_pending_shutdowns.clear();
    }
}

ValanNetwork::ValanNetwork(const FbTk::FbWindow &parent)
    :

      ToolbarItem(ToolbarItem::FIXED),

      m_window(parent, 0, 0, 128, 96, ExposureMask),

      m_display(FbTk::App::instance()->display()), m_gc(0),

      m_black(0), m_gold(0), m_green(0), m_gray(0), m_red(0),

      m_context(g_main_context_new()), m_cancel(g_cancellable_new()),
      m_async(new AsyncState{this}),

      m_client(nullptr),

      m_ethernet(false), m_wifi(false), m_wifi_enabled(false),
      m_internet(false), m_ready(false), m_visible(false),

      m_strength(0) {

    XWindowAttributes attr;

    XGetWindowAttributes(m_display, m_window.window(), &attr);

    m_black = getColor(m_display, attr.colormap, "#101010", 0);

    m_gold = getColor(m_display, attr.colormap, "#D4AF37", 0xFFFFFF);

    m_green = getColor(m_display, attr.colormap, "#39D878", m_gold);

    m_gray = getColor(m_display, attr.colormap, "#666666", m_gold);

    m_red = getColor(m_display, attr.colormap, "#FF4545", m_gold);

    m_gc = XCreateGC(m_display, m_window.window(), 0, 0);

    // Inherit the toolbar background.
    XSetWindowBackgroundPixmap(m_display, m_window.window(), ParentRelative);

    FbTk::EventManager::instance()->add(*this, m_window.window());

    FbTk::RefCount<FbTk::Command<void>> cmd(
        new FbTk::SimpleCommand<ValanNetwork>(*this,
                                              &ValanNetwork::updateNetwork));

    m_timer.setCommand(cmd);

    // Create and initialize NMClient separately.
    g_main_context_push_thread_default(m_context);

    m_client = NM_CLIENT(g_object_new(NM_TYPE_CLIENT, nullptr));

    g_async_initable_init_async(G_ASYNC_INITABLE(m_client), G_PRIORITY_DEFAULT,
                                m_cancel, &ValanNetwork::clientReady, m_async);

    g_main_context_pop_thread_default(m_context);

    m_timer.setTimeout(250000, true);
}

ValanNetwork::~ValanNetwork() {

    m_timer.stop();

    if (m_async) {

        m_async->owner = nullptr;
    }

    if (m_connectivity_async)
        m_connectivity_async->owner = nullptr;

    // Transfer ownership to the shutdown queue.
    auto state = std::unique_ptr<ShutdownState>(
        new ShutdownState(m_context, m_cancel));

    if (m_client) {
        g_weak_ref_set(
            &state->watcher,
            nm_client_get_context_busy_watcher(m_client));
        g_main_context_push_thread_default(m_context);

        nm_client_wait_shutdown(
            m_client,
            FALSE,
            nullptr,
            &ValanNetwork::shutdownReady,
            state.get());

        g_main_context_pop_thread_default(m_context);

        g_cancellable_cancel(m_cancel);

        g_object_unref(m_client);

        m_client = nullptr;

    } else {

        g_cancellable_cancel(m_cancel);

        state->completed = true;
    }

    s_pending_shutdowns.push_back(std::move(state));

    m_context = nullptr;
    m_cancel = nullptr;

    // Continue cleanup independently of this item.
    auto &timer = shutdownTimer();

    timer.fireOnce(true);

    timer.setFunctor([]() {
        ValanNetwork::processPending();
    });
    if (!timer.isTiming())
        timer.setTimeout(25000, true);

    FbTk::EventManager::instance()->remove(
        m_window.window());

    if (m_gc)
        XFreeGC(m_display, m_gc);
}

void ValanNetwork::clientReady(GObject *source, GAsyncResult *result,
                               gpointer data) {

    AsyncState *state = static_cast<AsyncState *>(data);

    GError *error = nullptr;

    const gboolean initialized =
        g_async_initable_init_finish(G_ASYNC_INITABLE(source), result, &error);

    ValanNetwork *self = state->owner;

    if (self) {

        self->m_async = nullptr;

        self->m_client_initialized = initialized;
    }

    if (error) {

        if (!g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED)) {

            std::fprintf(stderr, "ValanNetwork: %s\n", error->message);
        }

        g_error_free(error);
    }

    delete state;
}

void ValanNetwork::move(int x, int y) {
    m_window.move(x, y);
}

void ValanNetwork::resize(unsigned int w, unsigned int h) {
    m_window.resize(w, h);
    redraw();
}

void ValanNetwork::moveResize(int x, int y, unsigned int w, unsigned int h) {

    m_window.moveResize(x, y, w, h);
    redraw();
}

void ValanNetwork::show() {
    m_visible = true;
    m_window.show();
    redraw();
}

void ValanNetwork::hide() {
    m_visible = false;
    m_window.hide();
}

unsigned int ValanNetwork::width() const {
    return m_window.width();
}

unsigned int ValanNetwork::preferredWidth() const {
    return 128;
}

unsigned int ValanNetwork::height() const {
    return m_window.height();
}

unsigned int ValanNetwork::preferredHeight(unsigned int thickness) const {

    return thickness;
}

unsigned int ValanNetwork::borderWidth() const {
    return m_window.borderWidth();
}

void ValanNetwork::renderTheme(int alpha) {
    (void)alpha;
    redraw();
}

void ValanNetwork::parentMoved() {
    redraw();
}

void ValanNetwork::updateSizing() {
    redraw();
}

void ValanNetwork::exposeEvent(XExposeEvent &event) {

    if (event.count == 0)
        redraw();
}
void ValanNetwork::checkConnectivity() {

    if (!m_client || !m_client_initialized || !m_connectivity_available)
        return;

    // Never start overlapping connectivity checks.
    if (m_connectivity_async)
        return;

    const uint64_t now = FbTk::FbTime::mono();

    const uint64_t interval = 30 * FbTk::FbTime::IN_SECONDS;

    if (m_last_connectivity_check != 0 &&
        now - m_last_connectivity_check < interval)
        return;

    m_last_connectivity_check = now;

    m_connectivity_async = new ConnectivityState{this};

    g_main_context_push_thread_default(m_context);

    nm_client_check_connectivity_async(m_client, m_cancel,
                                       &ValanNetwork::connectivityReady,
                                       m_connectivity_async);

    g_main_context_pop_thread_default(m_context);
}

void ValanNetwork::connectivityReady(GObject *source, GAsyncResult *result,
                                     gpointer data) {

    ConnectivityState *state = static_cast<ConnectivityState *>(data);

    GError *error = nullptr;

    nm_client_check_connectivity_finish(NM_CLIENT(source), result, &error);

    if (state->owner)
        state->owner->m_connectivity_async = nullptr;

    if (error) {
        if (!g_error_matches(error, G_IO_ERROR, G_IO_ERROR_CANCELLED)) {

            std::fprintf(stderr, "ValanNetwork connectivity: %s\n",
                         error->message);
        }

        g_error_free(error);
    }

    delete state;
}
void ValanNetwork::updateNetwork() {

    // Process pending GLib events without blocking.
    for (int i = 0; i < 16; ++i) {
        if (!g_main_context_iteration(m_context, FALSE))
            break;
    }

    bool ethernet = false;
    bool wifi = false;
    bool wifi_enabled = false;
    bool internet = false;
    bool connectivity_available = false;
    unsigned int strength = 0;

    const bool ready =
        m_client && m_client_initialized && nm_client_get_nm_running(m_client);

    if (ready) {

        wifi_enabled = nm_client_wireless_get_enabled(m_client);

        connectivity_available =
            nm_client_connectivity_check_get_available(m_client) &&
            nm_client_connectivity_check_get_enabled(m_client);

        internet = connectivity_available &&
                   nm_client_get_connectivity(m_client) == NM_CONNECTIVITY_FULL;

        const GPtrArray *devices = nm_client_get_devices(m_client);

        if (devices) {
            for (guint i = 0; i < devices->len; ++i) {

                NMDevice *device = NM_DEVICE(g_ptr_array_index(devices, i));

                if (nm_device_get_state(device) != NM_DEVICE_STATE_ACTIVATED)
                    continue;

                if (NM_IS_DEVICE_ETHERNET(device))
                    ethernet = true;

                if (NM_IS_DEVICE_WIFI(device)) {
                    wifi = true;

                    NMAccessPoint *ap = nm_device_wifi_get_active_access_point(
                        NM_DEVICE_WIFI(device));

                    if (ap) {
                        strength = std::max(
                            strength, static_cast<unsigned int>(
                                          nm_access_point_get_strength(ap)));
                    }
                }
            }
        }
    }

    if (ethernet != m_ethernet || wifi != m_wifi ||
        wifi_enabled != m_wifi_enabled || internet != m_internet ||
        strength != m_strength || ready != m_ready ||
        connectivity_available != m_connectivity_available) {

        m_ethernet = ethernet;
        m_wifi = wifi;
        m_wifi_enabled = wifi_enabled;
        m_internet = internet;
        m_strength = strength;
        m_ready = ready;
        m_connectivity_available = connectivity_available;
        redraw();
    }
    checkConnectivity();
}

void ValanNetwork::redraw() {

    if (!m_visible || !m_gc)
        return;

    Window win = m_window.window();

    XClearWindow(m_display, win);

    const int w = width();
    const int h = height();

    // Preserve the compact layout on small and vertical toolbars.
    const bool large = h >= 120 && orientation() != FbTk::ROT90 &&
                       orientation() != FbTk::ROT270;
#ifdef USE_XFT
    if (large && !m_status_loaded)
        m_status_loaded = m_status_font.load("sans:pixelsize=18");
#endif
    const bool use_font = large && m_status_loaded && m_status_font.height() <= 28;

    const int lan_x = w / 4;
    const int wifi_x = 3 * w / 4;
    const int cy = h / 3;

    XSetLineAttributes(m_display, m_gc, 2, LineSolid, CapRound, JoinRound);

    // Ethernet symbol.
    XSetForeground(m_display, m_gc, m_ethernet ? m_gold : m_gray);

    XDrawRectangle(m_display, win, m_gc, lan_x - 14, cy - 12, 28, 20);

    XDrawRectangle(m_display, win, m_gc, lan_x - 7, cy + 8, 14, 6);

    for (int i = 0; i < 4; ++i) {
        const int px = lan_x - 9 + i * 6;

        XDrawLine(m_display, win, m_gc, px, cy - 12, px, cy - 5);
    }

    drawText(m_display, win, m_gc, lan_x - 9, cy + 30, "LAN");

    // Wi-Fi signal arcs.
    for (int i = 1; i <= 3; ++i) {

        const int r = i * 7;

        unsigned long color = m_gray;

        if (m_ready && !m_wifi_enabled)
            color = m_red;
        else if (m_wifi &&
                 m_strength >= static_cast<unsigned int>((i - 1) * 33))
            color = m_gold;

        XSetForeground(m_display, m_gc, color);

        XDrawArc(m_display, win, m_gc, wifi_x - r, cy + 10 - r, 2 * r, 2 * r,
                 45 * 64, 90 * 64);
    }

    XSetForeground(m_display, m_gc, m_wifi ? m_gold : m_gray);

    XFillArc(m_display, win, m_gc, wifi_x - 2, cy + 8, 5, 5, 0, 360 * 64);

    char signal[24];

    if (m_wifi)
        std::snprintf(signal, sizeof(signal), "%u%%", m_strength);
    else
        std::snprintf(signal, sizeof(signal), "Wi-Fi");

    drawText(m_display, win, m_gc, wifi_x - 12, cy + 30, signal);

    // Internet connectivity indicator.
    XSetForeground(m_display, m_gc,
                   (!m_ready || !m_connectivity_available) ? m_gray
                   : m_internet                            ? m_green
                                                           : m_red);

    const int text_w = use_font ? m_status_font.textWidth("Internet", 8) : 0;
    if (use_font && text_w + 24 <= w) {
        // Centre the status dot and caption together.
        const int left = (w - text_w - 12) / 2;
        const int baseline = h - 8 - m_status_font.descent();
        const int middle = baseline - (m_status_font.ascent() - m_status_font.descent()) / 2;
        XFillArc(m_display, win, m_gc, left, middle - 3, 7, 7, 0, 360 * 64);
        m_status_font.drawText(m_window, m_window.screenNumber(), m_gc,
                               "Internet", 8, left + 12, baseline);
    } else {
        XFillArc(m_display, win, m_gc, w / 2 - 30, h - 17, 7, 7, 0, 360 * 64);
        drawText(m_display, win, m_gc, w / 2 - 18, h - 10, "Internet");
    }
}