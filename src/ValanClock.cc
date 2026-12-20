#include "ValanClock.hh"

#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/SimpleCommand.hh"
#include "FbTk/FbTime.hh"
#include "FbTk/MemFun.hh"

#include <X11/Xlib.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdio>

namespace {

const double PI = 3.14159265358979323846;

void drawHand(Display *dpy, Drawable target, GC gc, int cx, int cy,
              double angle, double length, int thickness, unsigned long color,
              bool arrow = false) {

    const double dx = std::sin(angle);
    const double dy = -std::cos(angle);

    const int x = cx + std::lround(dx * length);
    const int y = cy + std::lround(dy * length);

    XSetForeground(dpy, gc, color);

    XSetLineAttributes(dpy, gc, thickness, LineSolid, CapRound, JoinRound);

    if (!arrow) {
        XDrawLine(dpy, target, gc, cx, cy, x, y);
        return;
    }

    // Proportional triangular arrowhead.
    const double arrow_length = length * 0.35;
    const double arrow_width = length * 0.20;

    const double bx = x - dx * arrow_length;
    const double by = y - dy * arrow_length;

    // Draw the shaft.
    XDrawLine(dpy, target, gc, cx, cy, std::lround(bx), std::lround(by));

    // Draw the triangular tip.
    XPoint points[3] = {
        {static_cast<short>(x), static_cast<short>(y)},
        {static_cast<short>(std::lround(bx - dy * arrow_width)),
         static_cast<short>(std::lround(by + dx * arrow_width))},
        {static_cast<short>(std::lround(bx + dy * arrow_width)),
         static_cast<short>(std::lround(by - dx * arrow_width))}};

    XFillPolygon(dpy, target, gc, points, 3, Convex, CoordModeOrigin);
}

} // namespace

ValanClock::ValanClock(const FbTk::FbWindow &parent)
    : ToolbarItem(ToolbarItem::SQUARE),
      m_window(parent, 0, 0, 96, 96, ExposureMask),
      m_display(FbTk::App::instance()->display()), m_gc(0), m_buffer(),
      m_theme(parent.screenNumber()), m_visible(false) {

    m_gc = XCreateGC(m_display, m_window.window(), 0, 0);

    FbTk::EventManager::instance()->add(*this, m_window.window());

    FbTk::RefCount<FbTk::Command<void>> cmd(
        new FbTk::SimpleCommand<ValanClock>(*this, &ValanClock::updateTime));

    m_timer.setCommand(cmd);
    m_tracker.join(m_theme.reconfigSig(),
                   FbTk::MemFun(*this, &ValanClock::invalidateFace));
    updateTime();
}

ValanClock::~ValanClock() {
    m_timer.stop();

    FbTk::EventManager::instance()->remove(m_window.window());

    if (m_gc)
        XFreeGC(m_display, m_gc);
}

void ValanClock::move(int x, int y) {
    m_window.move(x, y);
    invalidateFace();
}

void ValanClock::resize(unsigned int w, unsigned int h) {
    m_window.resize(w, h);
    invalidateFace();
}

void ValanClock::moveResize(int x, int y, unsigned int w, unsigned int h) {
    m_window.moveResize(x, y, w, h);
    invalidateFace();
}

void ValanClock::show() {
    m_face_dirty = true;
    m_visible = true;
    m_window.show();
    updateTime();
}

void ValanClock::hide() {
    m_visible = false;
    m_timer.stop();
    m_window.hide();
}

unsigned int ValanClock::width() const {
    return m_window.width();
}

unsigned int ValanClock::height() const {
    return m_window.height();
}

unsigned int ValanClock::borderWidth() const {
    return m_window.borderWidth();
}

void ValanClock::renderTheme(int alpha) {
    (void)alpha;
    invalidateFace();
}

void ValanClock::parentMoved() {
    invalidateFace();
}

void ValanClock::updateSizing() {
    invalidateFace();
}

void ValanClock::exposeEvent(XExposeEvent &event) {
    if (event.count == 0)
        redraw();
}

void ValanClock::updateTime() {
    if (!m_visible)
        return;

    redraw();

    const uint64_t now = FbTk::FbTime::system();

    m_timer.setTimeout(
        FbTk::FbTime::remainingNext(now, FbTk::FbTime::IN_SECONDS), true);
}

void ValanClock::invalidateFace() {
    m_face_dirty = true;
    redraw();
}

void ValanClock::redraw() {
    if (!m_visible || !m_gc)
        return;

    const unsigned int w = width();
    const unsigned int h = height();

    if (w < 16 || h < 16)
        return;

    // Create or resize the drawing buffer.
    if (m_buffer.drawable() == None || m_buffer.width() != w ||
        m_buffer.height() != h) {

        m_buffer = None;

        m_buffer.create(m_window.window(), w, h, m_window.depth());
    }

    if (m_buffer.drawable() == None)
        return;

    const Pixmap buffer = m_buffer.drawable();
    // Create or resize the cached clock face.
    if (m_face.drawable() == None || m_face.width() != w ||
        m_face.height() != h) {

        m_face = None;

        m_face.create(m_window.window(), w, h, m_window.depth());

        m_face_dirty = true;
    }

    if (m_face.drawable() == None)
        return;

    const Pixmap face = m_face.drawable();
    const int cx = w / 2;
    const int cy = h / 2;
    const int r = std::min(w, h) / 2 - 3;
    if (m_face_dirty) {
        // Proportional clock face geometry.
        const int tick_margin =
            std::max(2, static_cast<int>(std::lround(r * 0.04)));

        const int hour_tick =
            std::max(2, static_cast<int>(std::lround(r * 0.08)));

        const int minute_tick =
            std::max(1, static_cast<int>(std::lround(r * 0.03)));

        const int tick_outer = r - tick_margin;
        const int tick_inner = tick_outer - hour_tick;

        const double text_limit = tick_inner - 2.0;

        // Fill the buffer with the fallback background color.
        XSetForeground(m_display, m_gc, m_theme.faceColor().pixel());

        XFillRectangle(m_display, face, m_gc, 0, 0, w, h);

        // Reuse the toolbar's rendered background pixmap.
        const FbTk::FbWindow *parent = m_window.parent();

        if (parent) {
            const Pixmap background = parent->renderedBackgroundPixmap();

            const int x = m_window.x() + m_window.borderWidth();
            const int y = m_window.y() + m_window.borderWidth();

            if (background != None && background != ParentRelative &&
                parent->depth() == m_window.depth() && x >= 0 && y >= 0 &&
                static_cast<unsigned int>(x) + w <= parent->width() &&
                static_cast<unsigned int>(y) + h <= parent->height()) {

                XCopyArea(m_display, background, face, m_gc, x, y, w, h, 0,
                          0);
            }
        }

        // Draw the circular clock face.
        XSetForeground(m_display, m_gc, m_theme.faceColor().pixel());

        XFillArc(m_display, face, m_gc, cx - r, cy - r, 2 * r, 2 * r, 0,
                 360 * 64);

        XSetForeground(m_display, m_gc, m_theme.borderColor().pixel());

        XSetLineAttributes(m_display, m_gc, 2, LineSolid, CapRound, JoinRound);

        XDrawArc(m_display, face, m_gc, cx - r, cy - r, 2 * r, 2 * r, 0,
                 360 * 64);

        // Minute and hour markings.
        XSetForeground(m_display, m_gc, m_theme.tickColor().pixel());
        for (int i = 0; i < 60; ++i) {
            const double a = i * PI / 30.0;

            const int outer = tick_outer;

            const int inner = outer - (i % 5 == 0 ? hour_tick : minute_tick);

            const int x1 = cx + std::lround(std::sin(a) * inner);

            const int y1 = cy - std::lround(std::cos(a) * inner);

            const int x2 = cx + std::lround(std::sin(a) * outer);

            const int y2 = cy - std::lround(std::cos(a) * outer);

            XSetLineAttributes(m_display, m_gc, i % 5 == 0 ? 2 : 1, LineSolid,
                               CapRound, JoinRound);

            XDrawLine(m_display, face, m_gc, x1, y1, x2, y2);
        }

        // Adaptive clock numbers.
        const FbTk::Font &font = m_theme.font();

        struct ClockNumber {
            char text[4];
            int len;
            int x;
            int y;
            int left;
            int right;
            int top;
            int bottom;
        };

        ClockNumber numbers[12];

        const int ascent = font.ascent();
        const int descent = font.descent();

        // Allow some extra space around each number.
        const int padding = (font.hasShadow() || font.hasHalo()) ? 4 : 2;

        // Calculate number positions for a given radius.
        auto placeNumbers = [&](double number_radius) {
            for (int i = 0; i < 12; ++i) {

                auto &n = numbers[i];

                const double a = (i + 1) * PI / 6.0;

                n.len = std::snprintf(n.text, sizeof(n.text), "%d", i + 1);

                const int tw = font.textWidth(n.text, n.len);

                const int x = cx + std::lround(std::sin(a) * number_radius);

                const int y = cy - std::lround(std::cos(a) * number_radius);

                n.x = x - tw / 2;
                n.y = y + (ascent - descent) / 2;

                n.left = n.x - padding;
                n.right = n.x + tw + padding;
                n.top = n.y - ascent - padding;
                n.bottom = n.y + descent + padding;
            }
        };

        // Check whether a presentation fits the clock face.
        auto fits = [&](int step) {
            const double limit = text_limit;

            if (limit <= 0)
                return false;

            for (int i = step - 1; i < 12; i += step) {

                const auto &a = numbers[i];

                // Keep the entire text inside the tick marks.
                const double dx =
                    std::max(std::abs(a.left - cx), std::abs(a.right - cx));

                const double dy =
                    std::max(std::abs(a.top - cy), std::abs(a.bottom - cy));

                if (dx * dx + dy * dy > limit * limit)
                    return false;

                // Check for overlapping text rectangles.
                for (int j = i + step; j < 12; j += step) {

                    const auto &b = numbers[j];

                    if (a.left < b.right && a.right > b.left &&
                        a.top < b.bottom && a.bottom > b.top)
                        return false;
                }
            }

            return true;
        };

        // Prefer twelve numbers, then four, then none.
        // Search from the outermost to the innermost radius.
        const int modes[] = {1, 3};

        int step = 0;

        const int max_radius = static_cast<int>(text_limit);

        const int min_radius = std::max(1, static_cast<int>(r * 0.45));

        for (const int mode : modes) {

            for (int nr = max_radius; nr >= min_radius; --nr) {

                placeNumbers(nr);

                if (fits(mode)) {

                    step = mode;

                    break;
                }
            }

            if (step != 0)
                break;
        }

        if (step > 0) {

            for (int i = step - 1; i < 12; i += step) {

                const auto &n = numbers[i];

                font.drawText(m_face, m_window.screenNumber(), m_gc, n.text,
                              n.len, n.x, n.y);
            }
        }
        m_face_dirty = false;
    }

    // Copy the cached face to the drawing buffer.
    XCopyArea(m_display, face, buffer, m_gc, 0, 0, w, h, 0, 0);
    // Read local system time.
    const time_t now = static_cast<time_t>(FbTk::FbTime::system() / 1000000L);

    struct tm *t = localtime(&now);

    if (!t)
        return;

    const double seconds = t->tm_sec;

    const double minutes = t->tm_min + seconds / 60.0;

    const double hours = (t->tm_hour % 12) + minutes / 60.0;

    // Hour hand.
    drawHand(m_display, buffer, m_gc, cx, cy, hours * PI / 6.0, r * 0.48, 4,
             m_theme.handColor().pixel(), true);

    // Minute hand.
    drawHand(m_display, buffer, m_gc, cx, cy, minutes * PI / 30.0, r * 0.72, 2,
             m_theme.handColor().pixel());

    // Optional second hand.
    if (m_theme.showSeconds()) {
        drawHand(m_display, buffer, m_gc, cx, cy, seconds * PI / 30.0, r * 0.85,
                 m_theme.secondWidth(), m_theme.secondColor().pixel());
    }

    // Centre.
    XSetForeground(m_display, m_gc, m_theme.handColor().pixel());

    XFillArc(m_display, buffer, m_gc, cx - 3, cy - 3, 6, 6, 0, 360 * 64);

    // Copy the completed clock to the window.
    XCopyArea(m_display, buffer, m_window.window(), m_gc, 0, 0, w, h, 0, 0);
}