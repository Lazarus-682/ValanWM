// SPDX-License-Identifier: MIT
#include "ValanWorkspaces.hh"
#include "ValanHoneycombTool.hh"
#include "Screen.hh"
#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/MemFun.hh"
#include <algorithm>

namespace {
// Reserve four slots so changing workspaces never shifts adjacent tools.
int stepFor(int thickness) {
    return std::max(1, std::min(29, (thickness - 6) * 29 / 50));
}

struct Layout {
    int step, span, start, top;
    Layout(int length, int thickness, int count) {
        step = std::min(stepFor(thickness), std::max(0, (length - 4) / 5));
        span = std::min(thickness - 3, (step * 50 + 14) / 29);
        start = (length - (count + 1) * step) / 2;
        top = (thickness - span) / 2;
    }
    bool valid() const { return step >= 2 && span >= 2; }
    bool contains(int i, int x, int y) const {
        if (!valid() || y < top || y > top + span) return false;
        const int dx = x - start - (i + 1) * step;
        const int depth = i % 2 ? top + span - y : y - top;
        return dx * span >= -depth * step && dx * span <= depth * step;
    }
};
}

ValanWorkspaces::ValanWorkspaces(const FbTk::FbWindow &parent, BScreen &screen)
    : ToolbarItem(ToolbarItem::FIXED), m_screen(screen),
      m_window(parent, 0, 0, 151, 56, ExposureMask | ButtonPressMask |
               EnterWindowMask | LeaveWindowMask | PointerMotionMask),
      m_gc(m_window), m_hover(screen) {
    const char *colors[] = {"#D4AF37", "#375CD4", "#37D461", "#D437AA"};
    for (unsigned int i = 0; i < m_colors.size(); ++i)
        m_colors[i].setFromString(colors[i], screen.screenNumber());
    m_window.setBackgroundPixmap(ParentRelative);
    FbTk::EventManager::instance()->add(*this, m_window);
    m_slots.join(screen.iconListSig(), FbTk::MemFun(*this, &ValanWorkspaces::changed));
    m_slots.join(screen.currentWorkspaceSig(), FbTk::MemFun(*this, &ValanWorkspaces::changed));
    m_slots.join(screen.workspaceCountSig(), FbTk::MemFun(*this, &ValanWorkspaces::changed));
}

ValanWorkspaces::~ValanWorkspaces() {
    FbTk::EventManager::instance()->remove(m_window);
}

unsigned int ValanWorkspaces::preferredLength(FbTk::Orientation, unsigned int thickness) const {
    if (m_grouped)
        return ValanHoneycombTool::pairLayout(m_screen, static_cast<int>(thickness) - m_padding).length;
    return 5 * stepFor(static_cast<int>(thickness)) + 6;
}

void ValanWorkspaces::redraw() {
    m_window.clear();
    const unsigned int active = m_screen.currentWorkspaceID();
    const unsigned int first = active / 4 * 4;
    if (first >= m_screen.numberOfWorkspaces()) return;
    const int count = std::min<size_t>(4, m_screen.numberOfWorkspaces() - first);
    const bool v = vertical();
    const int length = v ? height() : width();
    const int thickness = v ? width() : height();
    const auto box = m_grouped ? ValanHoneycombTool::pairLayout(m_screen, thickness)
                               : ValanHoneycombTool::Pair{length, 0, 0, length, thickness};
    Layout g(box.w, box.h, count);
    g.start += box.x;
    g.top += box.y;
    if (!g.valid()) return;

    if (m_grouped)
        ValanHoneycombTool::paintCells(m_screen, m_window.window(), m_gc, m_colors[0],
                                       v, length, thickness, true);
    Display *display = FbTk::App::instance()->display();
    const auto point = [v](int x, int y) {
        return XPoint{static_cast<short>(v ? y : x), static_cast<short>(v ? x : y)};
    };
    XSetLineAttributes(display, m_gc.gc(), g.step >= 12 ? 2 : 1,
                       LineSolid, CapRound, JoinRound);
    for (int i = 0; i < count; ++i) {
        const int x = g.start + i * g.step;
        const int base = g.top + (i % 2 ? 0 : g.span);
        const int tip = g.top + (i % 2 ? g.span : 0);
        XPoint p[] = {point(x, base), point(x + g.step, tip),
                      point(x + 2 * g.step, base), point(x, base)};
        m_gc.setForeground(m_colors[i]);
        if (first + i == active)
            XFillPolygon(display, m_window.window(), m_gc.gc(), p, 3, Convex, CoordModeOrigin);
        XDrawLines(display, m_window.window(), m_gc.gc(), p, 4, CoordModeOrigin);
    }
}

void ValanWorkspaces::enterNotifyEvent(XCrossingEvent &event) {
    if (m_grouped && event.mode == NotifyNormal)
        ValanHoneycombTool::hoverCell(m_screen, m_hover, m_window, event.x, event.y, vertical(), true);
}

void ValanWorkspaces::motionNotifyEvent(XMotionEvent &event) {
    if (m_grouped && !(event.state & (Button1Mask | Button2Mask | Button3Mask)))
        ValanHoneycombTool::hoverCell(m_screen, m_hover, m_window, event.x, event.y, vertical(), true);
}

void ValanWorkspaces::buttonPressEvent(XButtonEvent &event) {
    m_hover.clear();
    if (m_grouped && (event.button == Button4 || event.button == Button5)) {
        const int x = vertical() ? event.y : event.x;
        const int y = vertical() ? event.x : event.y;
        const auto box = ValanHoneycombTool::pairLayout(m_screen, vertical() ? width() : height());
        if (x < box.x || x >= box.x + box.w || y < box.y || y >= box.y + box.h)
            return;
        const unsigned int first = m_screen.currentWorkspaceID() / 4 * 4;
        if (first >= m_screen.numberOfWorkspaces()) return;
        const int count = std::min<size_t>(4, m_screen.numberOfWorkspaces() - first);
        const Layout layout(box.w, box.h, count);
        bool hit = false;
        for (int i = 0; i < count; ++i)
            if (layout.contains(i, x - box.x, y - box.y)) hit = true;
        if (!hit) return;
    }
    if (event.button == Button4) { m_screen.prevWorkspace(); return; }
    if (event.button == Button5) { m_screen.nextWorkspace(); return; }
    if (event.button != Button1) return;

    const unsigned int first = m_screen.currentWorkspaceID() / 4 * 4;
    if (first >= m_screen.numberOfWorkspaces()) return;
    const int count = std::min<size_t>(4, m_screen.numberOfWorkspaces() - first);
    const bool v = vertical();
    const int length = v ? height() : width();
    const int thickness = v ? width() : height();
    const auto box = m_grouped ? ValanHoneycombTool::pairLayout(m_screen, thickness)
                               : ValanHoneycombTool::Pair{length, 0, 0, length, thickness};
    Layout g(box.w, box.h, count);
    g.start += box.x;
    g.top += box.y;
    for (int i = 0; i < count; ++i) {
        if (g.contains(i, v ? event.y : event.x, v ? event.x : event.y)) {
            m_screen.changeWorkspaceID(first + i);
            return;
        }
    }
    if (m_grouped)
        ValanHoneycombTool::clickCell(m_screen, v ? event.y : event.x,
                                      v ? event.x : event.y, length, thickness, true);
}
