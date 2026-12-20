// SPDX-License-Identifier: MIT
#include "ValanHoneycombTool.hh"
#include "ValanHoneycomb.hh"
#include "Screen.hh"
#include "Window.hh"
#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/MemFun.hh"
#include <algorithm>
#include <cstdlib>

namespace {
// Logical coordinates along and across the toolbar. The last row
// starts on the left so the yellow triangle can fit under the row above.
struct Grid {
    int r, q, left, top, cols;
    bool tucked;
    ValanHoneycombTool::Pair pair{};
    Grid(int length, int thickness, int limit, bool grouped = false) {
        tucked = grouped;
        const int fullQ = (limit * 7 + 6) / 12;
        const bool three = grouped && thickness >= 10 * fullQ + 6;
        cols = three ? 4 : 6;
        const int units = 2 * cols + 1;
        r = std::min(limit, (thickness - 5) / 4);
        if (!grouped)
            r = std::min(r, (length - 6) / units);
        q = std::min((thickness - 5) / (three ? 10 : 7), (r * 7 + 6) / 12);
        const int w = units * r, h = (three ? 10 : 7) * q;
        left = (length - w) / 2;
        top = (thickness - h) / 2;
        if (!grouped) return;

        const int step = std::max(1, std::min(29, (thickness - 6) * 29 / 50));
        const int span = (step * 50 + 14) / 29;
        const int tw = 5 * step + 6, th = span + 6;
        const int gap = 5;
        if (three && thickness >= h + span + gap + 6) {
            pair.length = std::max(w + 6, tw);
            left = (pair.length - w) / 2;
            top = (thickness - h - span - gap) / 2;
            pair.x = (pair.length - tw) / 2;
            pair.y = top + h + gap - 3;
        } else {
            // At the bottom of the protruding row's vertical edge the
            // triangle has receded by std::min(4*q, std::max(0, span - top - h + 4*q + 3 + std::max(0, top + h - span - 3))) * step / span. Leave room for strokes.
            left = 3;
            pair.y = std::max(0, top + h - span - 3);
            const int rise = std::max(0, pair.y + 3 + span - (top + h - 4*q));
            const int inset = std::max(0, std::min(r, rise * step / span) - gap);
            pair.x = w - inset;
            pair.length = pair.x + tw;
        }
        pair.w = tw;
        pair.h = th;
    }
    bool valid() const { return r >= 3 && q >= 2; }
    int cx(int i) const {
        const int shift = tucked ? (12 / cols - 1 - i / cols) % 2 : i / cols;
        return left + (1 + 2 * (i % cols) + shift) * r;
    }
    int cy(int i) const { return top + (2 + 3 * (i / cols)) * q; }
    bool contains(int i, int x, int y) const {
        const int dx = std::abs(x - cx(i)), dy = std::abs(y - cy(i));
        return valid() && dx <= r && dx * q + dy * r <= 2 * r * q;
    }
};

int radiusLimit(const BScreen &screen) {
    return screen.width() <= 1024 ? 16 : 22;
}

void drawIcon(Display *dpy, Window dst, GC gc, int screen,
              const FbTk::PixmapWithMask &src, int x, int y, unsigned int size) {
    if (!src.pixmap().drawable() || !src.width() || !src.height() || !size)
        return;
    const unsigned int longest = std::max(src.width(), src.height());
    const unsigned int w = std::max(1u, src.width() * size / longest);
    const unsigned int h = std::max(1u, src.height() * size / longest);
    FbTk::PixmapWithMask icon;
    icon.pixmap().copy(src.pixmap().drawable(), DefaultDepth(dpy, screen), screen);
    if (!icon.pixmap().drawable())
        return;
    if (src.mask().drawable())
        icon.mask().copy(src.mask().drawable(), 0, 0);
    icon.scale(w, h);
    x -= static_cast<int>(w / 2);
    y -= static_cast<int>(h / 2);
    XSetClipOrigin(dpy, gc, x, y);
    XSetClipMask(dpy, gc, icon.mask().drawable());
    XCopyArea(dpy, icon.pixmap().drawable(), dst, gc, 0, 0, w, h, x, y);
    XSetClipMask(dpy, gc, None);
    XSetClipOrigin(dpy, gc, 0, 0);
}
}

ValanHoneycombTool::ValanHoneycombTool(const FbTk::FbWindow &parent, BScreen &screen)
    : ToolbarItem(ToolbarItem::FIXED), m_screen(screen),
      m_window(parent, 0, 0, 214, 80, ExposureMask | ButtonPressMask |
               EnterWindowMask | LeaveWindowMask | PointerMotionMask),
      m_gc(m_window), m_gold("#D4AF37", screen.screenNumber()), m_hover(screen) {
    m_window.setBackgroundPixmap(ParentRelative);
    FbTk::EventManager::instance()->add(*this, m_window);
    m_slots.join(screen.iconListSig(), FbTk::MemFun(*this, &ValanHoneycombTool::changed));
    m_slots.join(screen.currentWorkspaceSig(), FbTk::MemFun(*this, &ValanHoneycombTool::changed));
}

ValanHoneycombTool::~ValanHoneycombTool() {
    FbTk::EventManager::instance()->remove(m_window);
}

unsigned int ValanHoneycombTool::preferredLength(FbTk::Orientation, unsigned int thickness) const {
    const Grid g(512, thickness, radiusLimit(m_screen));
    return 13 * std::max(3, g.r) + 6;
}

ValanHoneycombTool::Pair ValanHoneycombTool::pairLayout(const BScreen &screen, int thickness) {
    return Grid(0, thickness, radiusLimit(screen), true).pair;
}

void ValanHoneycombTool::redraw() {
    m_window.clear();
    const bool v = vertical();
    paintCells(m_screen, m_window.window(), m_gc, m_gold, v,
               v ? height() : width(), v ? width() : height(), false);
}

void ValanHoneycombTool::paintCells(BScreen &m_screen, Window dst, FbTk::GContext &m_gc,
                                    const FbTk::Color &m_gold, bool v,
                                    int length, int thickness, bool grouped) {
    const Grid g(length, thickness, radiusLimit(m_screen), grouped);
    if (!g.valid()) return;
    Display *dpy = FbTk::App::instance()->display();
    const auto icons = ValanHoneycomb::visibleIcons(m_screen);
    const auto point = [v](int x, int y) {
        return XPoint{static_cast<short>(v ? y : x), static_cast<short>(v ? x : y)};
    };
    XSetLineAttributes(dpy, m_gc.gc(), g.r >= 16 ? 2 : 1, LineSolid, CapRound, JoinRound);
    for (int i = 0; i < 12; ++i) {
        const int x = g.cx(i), y = g.cy(i), r = g.r, q = g.q;
        XPoint p[] = {point(x,y-2*q), point(x+r,y-q), point(x+r,y+q),
                      point(x,y+2*q), point(x-r,y+q), point(x-r,y-q), point(x,y-2*q)};
        if (icons[i]) {
            const FbTk::Color fill(icons[i]->frame().valanColorName(), m_screen.screenNumber());
            m_gc.setForeground(fill);
            XFillPolygon(dpy, dst, m_gc.gc(), p, 6, Convex, CoordModeOrigin);
            drawIcon(dpy, dst, m_gc.gc(), m_screen.screenNumber(), icons[i]->icon(),
                     v ? y : x, v ? x : y, std::min(r * 4 / 3, 2 * q + 2));
        }
        m_gc.setForeground(m_gold);
        XDrawLines(dpy, dst, m_gc.gc(), p, 7, CoordModeOrigin);
    }
}

void ValanHoneycombTool::enterNotifyEvent(XCrossingEvent &event) {
    if (!m_grouped && event.mode == NotifyNormal)
        ValanHoneycombTool::hoverCell(m_screen, m_hover, m_window, event.x, event.y, vertical(), false);
}

void ValanHoneycombTool::motionNotifyEvent(XMotionEvent &event) {
    if (!m_grouped && !(event.state & (Button1Mask | Button2Mask | Button3Mask)))
        ValanHoneycombTool::hoverCell(m_screen, m_hover, m_window, event.x, event.y, vertical(), false);
}

void ValanHoneycombTool::buttonPressEvent(XButtonEvent &event) {
    m_hover.clear();
    if (event.button != Button1) return;
    const bool v = vertical();
    clickCell(m_screen, v ? event.y : event.x, v ? event.x : event.y,
              v ? height() : width(), v ? width() : height(), false);
}

namespace {
int cellAt(const BScreen &screen, int x, int y, int length, int thickness, bool grouped) {
    const Grid grid(length, thickness, radiusLimit(screen), grouped);
    for (int i = 0; i < 12; ++i)
        if (grid.contains(i, x, y))
            return i;
    return -1;
}
}

void ValanHoneycombTool::hoverCell(BScreen &screen, ValanIconHover &hover,
                                   const FbTk::FbWindow &window, int x, int y,
                                   bool vertical, bool grouped) {
    const int index = cellAt(screen, vertical ? y : x, vertical ? x : y,
                             vertical ? window.height() : window.width(),
                             vertical ? window.width() : window.height(), grouped);
    if (index >= 0 && window.parent()) {
        if (hover.over(window.window(), index))
            return;
        if (auto *icon = ValanHoneycomb::visibleIcons(screen)[index]) {
            hover.show(window.window(), index, *icon, *window.parent(), vertical);
            return;
        }
    }
    hover.clear();
}

void ValanHoneycombTool::clickCell(BScreen &screen, int x, int y, int length,
                                   int thickness, bool grouped) {
    const int index = cellAt(screen, x, y, length, thickness, grouped);
    if (index >= 0) {
        if (auto *icon = ValanHoneycomb::visibleIcons(screen)[index])
            icon->deiconify(true);
    }
}
