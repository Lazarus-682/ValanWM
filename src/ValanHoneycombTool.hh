// SPDX-License-Identifier: MIT
#ifndef VALANHONEYCOMBTOOL_HH
#define VALANHONEYCOMBTOOL_HH

#include "ToolbarItem.hh"
#include "ValanHoneycomb.hh"
#include "FbTk/Color.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/GContext.hh"

class BScreen;

class ValanHoneycombTool final : public ToolbarItem, public FbTk::EventHandler {
public:
    ValanHoneycombTool(const FbTk::FbWindow &parent, BScreen &screen);
    ~ValanHoneycombTool() override;
    void setGrouped(bool value) {
        if (value != m_grouped) m_hover.clear();
        m_grouped = value;
    }
    bool active() override { return !m_grouped; }
    struct Pair {
        int length, x, y, w, h;
    };
    static Pair pairLayout(const BScreen &, int thickness);
    static void paintCells(BScreen &, Window, FbTk::GContext &, const FbTk::Color &,
                           bool vertical, int length, int thickness, bool grouped);
    static void hoverCell(BScreen &, ValanIconHover &, const FbTk::FbWindow &,
                          int x, int y, bool vertical, bool grouped);
    static void clickCell(BScreen &, int x, int y, int length, int thickness, bool grouped);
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

private:
    void changed(BScreen &) { m_hover.clear(); redraw(); }
    void redraw();
    bool vertical() const {
        return orientation() == FbTk::ROT90 || orientation() == FbTk::ROT270;
    }
    bool m_grouped = false;
    BScreen &m_screen;
    FbTk::FbWindow m_window;
    FbTk::GContext m_gc;
    FbTk::Color m_gold;
    ValanIconHover m_hover;
    FbTk::SignalTracker m_slots;
};
#endif
