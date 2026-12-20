#include "ValanAudio.hh"

#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/SimpleCommand.hh"

#include "Screen.hh"
#include "ScreenPlacement.hh"
#include "Layer.hh"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {

unsigned long audioColor(Display *dpy, Colormap cmap, const char *name,
                         unsigned long fallback) {
    XColor color, exact;

    if (XAllocNamedColor(dpy, cmap, name, &color, &exact))
        return color.pixel;

    return fallback;
}

void releaseOperation(pa_operation *op) {
    if (op)
        pa_operation_unref(op);
}

} // namespace

class ValanAudio::SelectSinkCommand : public FbTk::Command<void> {

  public:
    SelectSinkCommand(ValanAudio &audio, const std::string &name)
        : m_audio(audio), m_name(name) {
    }

    void execute() override {
        m_audio.selectSink(m_name);
    }

  private:
    ValanAudio &m_audio;
    std::string m_name;
};

ValanAudio::ValanAudio(const FbTk::FbWindow &parent, BScreen &screen)
    :

      ToolbarItem(ToolbarItem::FIXED),

      m_screen(screen),

      m_audio_menu(screen.menuTheme(), screen.imageControl(),
                   *screen.layerManager().getLayer(ResourceLayer::MENU)),

      m_window(parent, 0, 0, 144, 96, ExposureMask | ButtonPressMask),
      m_display(FbTk::App::instance()->display()), m_gc(0),

      m_black(0), m_gold(0), m_gray(0), m_red(0) {

    pa_cvolume_init(&m_volume);

    XWindowAttributes attr;

    XGetWindowAttributes(m_display, m_window.window(), &attr);

    m_black = audioColor(m_display, attr.colormap, "#101010", 0);

    m_gold = audioColor(m_display, attr.colormap, "#D4AF37", 0xFFFFFF);

    m_gray = audioColor(m_display, attr.colormap, "#666666", m_gold);

    m_red = audioColor(m_display, attr.colormap, "#FF4545", m_gold);

    m_gc = XCreateGC(m_display, m_window.window(), 0, 0);

    // Inherit the toolbar background.
    XSetWindowBackgroundPixmap(m_display, m_window.window(), ParentRelative);

    FbTk::EventManager::instance()->add(*this, m_window.window());

    FbTk::RefCount<FbTk::Command<void>> cmd(
        new FbTk::SimpleCommand<ValanAudio>(*this, &ValanAudio::updateAudio));

    m_timer.setCommand(cmd);

    m_audio_menu.setInternalMenu();

    m_audio_menu.setLabel(FbTk::BiDiString("Audio outputs"));

    m_audio_menu.insert("Scanning audio devices...");
    m_audio_menu.setItemEnabled(0, false);
    m_audio_menu.updateMenu();

    connectAudio();

    m_timer.setTimeout(100000, true);
}

ValanAudio::~ValanAudio() {

    m_timer.stop();
    m_audio_menu.hide();

    disconnectAudio();

    FbTk::EventManager::instance()->remove(m_window.window());

    if (m_gc)
        XFreeGC(m_display, m_gc);
}

void ValanAudio::connectAudio() {

    m_last_connect = FbTk::FbTime::mono();

    m_loop = pa_mainloop_new();

    if (!m_loop)
        return;

    m_context = pa_context_new(pa_mainloop_get_api(m_loop), "ValanAudio");

    if (!m_context) {
        disconnectAudio();
        return;
    }

    pa_context_set_state_callback(m_context, stateCallback, this);

    if (pa_context_connect(m_context, nullptr, PA_CONTEXT_NOFLAGS, nullptr) <
        0) {

        disconnectAudio();
    }
}

void ValanAudio::disconnectAudio() {
    m_sink_list_pending = false;
    m_sink_list_refresh = true;

    m_sinks.clear();
    m_pending_sinks.clear();
    m_ready = false;
    m_have_sink = false;
    m_refresh = false;
    m_query_pending = false;

    m_sink_name.clear();
    m_description.clear();

    pa_cvolume_init(&m_volume);

    if (m_context) {

        pa_context_set_state_callback(m_context, nullptr, nullptr);

        pa_context_set_subscribe_callback(m_context, nullptr, nullptr);

        pa_context_disconnect(m_context);
        pa_context_unref(m_context);

        m_context = nullptr;
    }

    if (m_loop) {
        pa_mainloop_free(m_loop);
        m_loop = nullptr;
    }
}

void ValanAudio::stateCallback(pa_context *context, void *data) {

    ValanAudio *self = static_cast<ValanAudio *>(data);

    switch (pa_context_get_state(context)) {

    case PA_CONTEXT_READY:

        self->m_ready = true;

        pa_context_set_subscribe_callback(context, subscriptionCallback, self);

        releaseOperation(pa_context_subscribe(
            context,
            static_cast<pa_subscription_mask_t>(PA_SUBSCRIPTION_MASK_SINK |
                                                PA_SUBSCRIPTION_MASK_SERVER),
            nullptr, nullptr));

        self->m_refresh = true;
        break;

    case PA_CONTEXT_FAILED:
    case PA_CONTEXT_TERMINATED:

        self->m_ready = false;
        self->m_have_sink = false;
        self->redraw();
        break;

    default:
        break;
    }
}

void ValanAudio::subscriptionCallback(pa_context *,
                                      pa_subscription_event_type_t type,
                                      uint32_t, void *data) {

    ValanAudio *self = static_cast<ValanAudio *>(data);

    std::fprintf(stderr, "ValanAudio: subscription event=0x%x\n",
                 static_cast<unsigned int>(type));

    self->m_refresh = true;

    const auto facility = type & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;

    const auto action = type & PA_SUBSCRIPTION_EVENT_TYPE_MASK;

    if (facility == PA_SUBSCRIPTION_EVENT_SERVER ||
        (facility == PA_SUBSCRIPTION_EVENT_SINK &&
         action != PA_SUBSCRIPTION_EVENT_CHANGE)) {

        self->m_sink_list_refresh = true;
    }
}

void ValanAudio::requestStatus() {

    if (!m_ready || !m_context || m_query_pending)
        return;

    m_refresh = false;
    m_query_pending = true;
    m_query_generation = m_volume_generation;

    pa_operation *op =
        pa_context_get_server_info(m_context, serverCallback, this);

    if (op) {
        pa_operation_unref(op);
    } else {
        m_query_pending = false;
    }
}

void ValanAudio::serverCallback(pa_context *context, const pa_server_info *info,
                                void *data) {

    ValanAudio *self = static_cast<ValanAudio *>(data);

    if (!info || !info->default_sink_name) {

        self->m_have_sink = false;
        self->m_query_pending = false;
        self->redraw();
        return;
    }

    if (self->m_sink_name != info->default_sink_name) {

        self->m_have_sink = false;
        ++self->m_volume_generation;

        self->m_query_generation = self->m_volume_generation;
    }

    self->m_sink_name = info->default_sink_name;

    std::fprintf(stderr, "ValanAudio: default sink=%s\n",
                 self->m_sink_name.c_str());

    pa_operation *op = pa_context_get_sink_info_by_name(
        context, self->m_sink_name.c_str(), sinkCallback, self);

    if (op) {
        pa_operation_unref(op);
    } else {
        self->m_query_pending = false;
        self->m_have_sink = false;
        self->redraw();
    }
}

void ValanAudio::sinkCallback(pa_context *, const pa_sink_info *info, int eol,
                              void *data) {

    ValanAudio *self = static_cast<ValanAudio *>(data);

    if (eol != 0) {

        self->m_query_pending = false;

        if (eol < 0) {
            self->m_have_sink = false;
            self->redraw();
        }

        return;
    }

    if (!info)
        return;

    if (self->m_query_generation == self->m_volume_generation) {

        self->m_volume = info->volume;

    } else {

        self->m_refresh = true;
    }
    self->m_muted = info->mute != 0;

    self->m_description =
        info->description ? info->description : self->m_sink_name;

    self->m_have_sink = pa_cvolume_valid(&self->m_volume);

    self->redraw();
}

void ValanAudio::updateAudio() {

    if (m_loop) {

        // Process a bounded number of events.
        // Never block the window manager.
        for (int i = 0; i < 16; ++i) {

            int result = pa_mainloop_iterate(m_loop, 0, nullptr);

            if (result <= 0)
                break;
        }
    }

    if (m_context) {

        pa_context_state_t state = pa_context_get_state(m_context);

        if (state == PA_CONTEXT_FAILED || state == PA_CONTEXT_TERMINATED) {

            disconnectAudio();
            redraw();
        }
    }

    if (!m_context) {

        const uint64_t now = FbTk::FbTime::mono();

        if (now - m_last_connect >= 5 * FbTk::FbTime::IN_SECONDS) {

            connectAudio();
        }

        return;
    }

    if (m_refresh && !m_query_pending)
        requestStatus();

    if (m_sink_list_refresh && !m_sink_list_pending)
        requestSinkList();
}

void ValanAudio::changeVolume(int delta) {

    if (!m_ready || !m_have_sink || !m_context ||
        !pa_cvolume_valid(&m_volume) || delta == 0)
        return;

    pa_volume_t current = pa_cvolume_max(&m_volume);

    pa_volume_t target;

    if (current == PA_VOLUME_MUTED) {

        if (delta < 0)
            return;

        target = pa_sw_volume_from_dB(-120.0);

    } else {

        double db = pa_sw_volume_to_dB(current);

        // One decibel per mouse wheel step.
        db += delta > 0 ? 1.0 : -1.0;

        if (db < -120.0) {
            target = PA_VOLUME_MUTED;
        } else {
            target = pa_sw_volume_from_dB(std::min(0.0, db));
        }
    }

    pa_cvolume volume = m_volume;

    // Preserve the relative channel balance.
    pa_cvolume_scale(&volume, target);

    pa_operation *op = pa_context_set_sink_volume_by_name(
        m_context, m_sink_name.c_str(), &volume, nullptr, nullptr);

    if (op) {

        pa_operation_unref(op);

        ++m_volume_generation;

        m_volume = volume;
        m_refresh = true;
        redraw();
    }
}
void ValanAudio::toggleMute() {

    if (!m_ready || !m_have_sink || !m_context)
        return;

    pa_operation *op = pa_context_set_sink_mute_by_name(
        m_context, m_sink_name.c_str(), !m_muted, nullptr, nullptr);

    if (op) {

        pa_operation_unref(op);

        m_muted = !m_muted;
        m_refresh = true;
        redraw();
    }
}

void ValanAudio::showAudioMenu(int x, int y) {

    FbTk::Menu::hideShownMenu();

    rebuildAudioMenu();

    m_screen.placementStrategy().placeAndShowMenu(m_audio_menu, x, y, false);
}

void ValanAudio::buttonPressEvent(XButtonEvent &event) {

    switch (event.button) {

    case Button1:
        toggleMute();
        break;
    case Button3:
        showAudioMenu(event.x_root, event.y_root);
        break;

    case Button4:
        changeVolume(5);
        break;

    case Button5:
        changeVolume(-5);
        break;

    default:
        break;
    }
}

void ValanAudio::move(int x, int y) {
    m_window.move(x, y);
}

void ValanAudio::resize(unsigned int w, unsigned int h) {

    m_window.resize(w, h);
    redraw();
}

void ValanAudio::moveResize(int x, int y, unsigned int w, unsigned int h) {

    m_window.moveResize(x, y, w, h);
    redraw();
}

void ValanAudio::show() {

    m_visible = true;
    m_window.show();
    redraw();
}

void ValanAudio::hide() {

    m_visible = false;
    m_window.hide();
}

unsigned int ValanAudio::width() const {
    return m_window.width();
}

unsigned int ValanAudio::preferredWidth() const {
    return 144;
}

unsigned int ValanAudio::height() const {
    return m_window.height();
}

unsigned int ValanAudio::preferredHeight(unsigned int thickness) const {

    return thickness;
}

unsigned int ValanAudio::borderWidth() const {
    return m_window.borderWidth();
}

void ValanAudio::renderTheme(int alpha) {
    (void)alpha;
    redraw();
}

void ValanAudio::parentMoved() {
    redraw();
}

void ValanAudio::updateSizing() {
    redraw();
}

void ValanAudio::exposeEvent(XExposeEvent &event) {

    if (event.count == 0)
        redraw();
}

void ValanAudio::requestSinkList() {

    if (!m_ready || !m_context || m_sink_list_pending)
        return;

    m_pending_sinks.clear();

    m_sink_list_pending = true;
    m_sink_list_refresh = false;

    pa_operation *op =
        pa_context_get_sink_info_list(m_context, sinkListCallback, this);

    if (op) {
        pa_operation_unref(op);
    } else {
        m_sink_list_pending = false;
        m_sink_list_refresh = true;
    }
}

void ValanAudio::sinkListCallback(pa_context *, const pa_sink_info *info,
                                  int eol, void *data) {

    ValanAudio *self = static_cast<ValanAudio *>(data);

    if (eol != 0) {

        self->m_sink_list_pending = false;

        if (eol > 0) {
            self->m_sinks.swap(self->m_pending_sinks);
        }

        self->m_pending_sinks.clear();
        return;
    }

    if (!info || !info->name)
        return;

    AudioSink sink;

    sink.name = info->name;

    sink.description = info->description ? info->description : info->name;

    self->m_pending_sinks.push_back(sink);
}

void ValanAudio::rebuildAudioMenu() {

    m_audio_menu.removeAll();

    if (m_sinks.empty()) {

        m_audio_menu.insert(m_ready ? "No audio outputs available"
                                    : "Connecting to audio server...");

        m_audio_menu.setItemEnabled(0, false);

    } else {

        for (const auto &sink : m_sinks) {

            std::string label =
                (sink.name == m_sink_name ? "[*] " : "[ ] ") + sink.description;

            FbTk::RefCount<FbTk::Command<void>> cmd(
                new SelectSinkCommand(*this, sink.name));

            m_audio_menu.insertCommand(label, cmd);
        }
    }

    m_audio_menu.updateMenu();
}

void ValanAudio::selectSink(const std::string &name) {

    if (!m_ready || !m_context || name == m_sink_name)
        return;

    releaseOperation(pa_context_set_default_sink(m_context, name.c_str(),
                                                 selectSinkCallback, this));
}

void ValanAudio::selectSinkCallback(pa_context *, int success, void *data) {

    ValanAudio *self = static_cast<ValanAudio *>(data);

    if (success) {

        self->moveAudioStreams();

    } else {

        std::fprintf(stderr, "ValanAudio: sink selection failed\n");
    }

    self->m_refresh = true;
    self->m_sink_list_refresh = true;
}

void ValanAudio::redraw() {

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

    if (w < 40 || h < 40)
        return;

    unsigned long color = !m_have_sink ? m_gray : m_muted ? m_red : m_gold;

    XSetForeground(m_display, m_gc, color);

    XSetLineAttributes(m_display, m_gc, 2, LineSolid, CapRound, JoinRound);

    const int x = 12;
    const int y = h / 3;

    // Speaker symbol.
    XPoint speaker[] = {
        {static_cast<short>(x), static_cast<short>(y - 6)},

        {static_cast<short>(x + 7), static_cast<short>(y - 6)},

        {static_cast<short>(x + 16), static_cast<short>(y - 14)},

        {static_cast<short>(x + 16), static_cast<short>(y + 14)},

        {static_cast<short>(x + 7), static_cast<short>(y + 6)},

        {static_cast<short>(x), static_cast<short>(y + 6)}};

    XFillPolygon(m_display, win, m_gc, speaker, 6, Convex, CoordModeOrigin);

    if (m_muted) {

        XDrawLine(m_display, win, m_gc, x + 22, y - 6, x + 32, y + 6);

        XDrawLine(m_display, win, m_gc, x + 22, y + 6, x + 32, y - 6);

    } else if (m_have_sink) {

        for (int i = 1; i <= 2; ++i) {

            int r = i * 7;

            XDrawArc(m_display, win, m_gc, x + 12 - r, y - r, 2 * r, 2 * r,
                     -45 * 64, 90 * 64);
        }
    }

    unsigned int percent = 0;

    if (m_have_sink) {

        percent = static_cast<unsigned int>(
            100.0 * pa_cvolume_avg(&m_volume) / PA_VOLUME_NORM + 0.5);
    }

    char label[32];

    if (!m_have_sink)
        std::snprintf(label, sizeof(label), "--");
    else if (m_muted)
        std::snprintf(label, sizeof(label), "Mute");
    else
        std::snprintf(label, sizeof(label), "%u%%", percent);

    const int label_len = std::strlen(label);
    if (use_font && w >= 70 &&
        m_status_font.textWidth(label, label_len) <= static_cast<unsigned int>(w - 70)) {
        const int baseline = y + (m_status_font.ascent() - m_status_font.descent()) / 2;
        m_status_font.drawText(m_window, m_window.screenNumber(), m_gc,
                               label, label_len, 58, baseline);
    } else {
        XDrawString(m_display, win, m_gc, 58, y + 4, label, label_len);
    }

    // Volume bar.
    const int bar_x = 12;
    const int bar_y = h / 2 + 5;
    const int bar_w = w - 24;
    const int bar_h = 8;

    XSetForeground(m_display, m_gc, m_gray);

    XDrawRectangle(m_display, win, m_gc, bar_x, bar_y, bar_w, bar_h);

    if (m_have_sink && !m_muted) {

        XSetForeground(m_display, m_gc, m_gold);

        const int fill = (bar_w - 2) * std::min(percent, 100u) / 100;

        if (fill > 0) {

            XFillRectangle(m_display, win, m_gc, bar_x + 1, bar_y + 1, fill,
                           bar_h - 1);
        }
    }

    const char *status = !m_ready       ? "No audio server"
                         : !m_have_sink ? "No output"
                         : m_muted      ? "Muted"
                                        : "Audio";

    XSetForeground(m_display, m_gc, color);

    const int status_len = std::strlen(status);
    if (use_font && m_status_font.textWidth(status, status_len) <=
                        static_cast<unsigned int>(w - 24)) {
        m_status_font.drawText(m_window, m_window.screenNumber(), m_gc,
                               status, status_len, 12, h - 8 - m_status_font.descent());
    } else {
        XDrawString(m_display, win, m_gc, 12, h - 12, status, status_len);
    }
}

void ValanAudio::moveAudioStreams() {

    if (!m_ready || !m_context)
        return;

    releaseOperation(pa_context_get_sink_input_info_list(
        m_context, moveSinkInputCallback, this));
}

void ValanAudio::moveSinkInputCallback(pa_context *context,
                                       const pa_sink_input_info *info, int eol,
                                       void *data) {

    if (eol != 0 || !info)
        return;

    (void)data;

    releaseOperation(pa_context_move_sink_input_by_name(
        context, info->index, "@DEFAULT_SINK@", nullptr, nullptr));
}