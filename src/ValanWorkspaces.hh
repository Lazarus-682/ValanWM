// SPDX-License-Identifier: MIT
#ifndef VALANWORKSPACES_HH
#define VALANWORKSPACES_HH

#include "ToolbarItem.hh"
#include "ValanHoneycomb.hh"
#include "FbTk/Color.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/GContext.hh"
#include <array>

class BScreen;

class ValanWorkspaces final : public ToolbarItem, public FbTk::EventHandler {
public:
    ValanWorkspaces(const FbTk::FbWindow &parent, BScreen &screen);
    ~ValanWorkspaces() override;
    void setGrouped(bool value, int padding) {
        if (value != m_grouped) m_hover.clear();
        m_grouped = value;
        m_padding = padding;
    }
    void move(int x, int y) override { m_hover.clear(); m_window.move(x, y); redraw(); }
    void resize(unsigned int w, unsigned int h) override { m_hover.clear(); m_window.resize(w, h); redraw(); }
    void moveResize(int x, int y, unsigned int w, unsigned int h) override {
        m_hover.clear();
        m_window.moveResize(x, y, w, h);
        redraw();
    }
    void show() override { m_window.show(); redraw(); }
    void hide() override { m_hover.clear(); m_window.hide(); }
    unsigned int width() const override { return m_window.width(); }
    unsigned int height() const override { return m_window.height(); }
    unsigned int borderWidth() const override { return 0; }
    unsigned int preferredLength(FbTk::Orientation, unsigned int thickness) const override;
    void renderTheme(int) override { redraw(); }
    void parentMoved() override { m_hover.clear(); redraw(); }
    void updateSizing() override {}
    void exposeEvent(XExposeEvent &event) override { if (!event.count) redraw(); }
    void enterNotifyEvent(XCrossingEvent &event) override;
    void motionNotifyEvent(XMotionEvent &event) override;
    void leaveNotifyEvent(XCrossingEvent &) override { m_hover.clear(); }
    void buttonPressEvent(XButtonEvent &event) override;
    bool ownsWindow(Window w) const { return w == m_window.window(); }

private:
    void changed(BScreen &) { m_hover.clear(); redraw(); }
    void redraw();
    bool vertical() const {
        return orientation() == FbTk::ROT90 || orientation() == FbTk::ROT270;
    }
    bool m_grouped = false;
    int m_padding = 0;
    BScreen &m_screen;
    FbTk::FbWindow m_window;
    FbTk::GContext m_gc;
    std::array<FbTk::Color, 4> m_colors;
    ValanIconHover m_hover;
    FbTk::SignalTracker m_slots;
};
#endif
