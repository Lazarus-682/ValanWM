#ifndef VALANCLOCK_HH
#define VALANCLOCK_HH

#include "ToolbarItem.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/Timer.hh"
#include "FbTk/Signal.hh"
#include "FbTk/FbPixmap.hh"
#include "ValanClockTheme.hh"

class ValanClock : public ToolbarItem, public FbTk::EventHandler {
  public:
    unsigned int preferredThickness() const override {
        return 96;
    }
    explicit ValanClock(const FbTk::FbWindow &parent);
    ~ValanClock();

    void move(int x, int y) override;
    void resize(unsigned int w, unsigned int h) override;

    void moveResize(int x, int y, unsigned int w, unsigned int h) override;

    void show() override;
    void hide() override;

    unsigned int width() const override;
    unsigned int height() const override;
    unsigned int borderWidth() const override;

    void renderTheme(int alpha) override;
    void parentMoved() override;
    void updateSizing() override;

    void exposeEvent(XExposeEvent &event) override;

  private:
    void updateTime();
    void redraw();

    FbTk::FbWindow m_window;
    FbTk::Timer m_timer;

    Display *m_display;
    GC m_gc;

    FbTk::FbPixmap m_buffer;
    FbTk::FbPixmap m_face;

    bool m_face_dirty = true;

    void invalidateFace();

    ValanClockTheme m_theme;

    bool m_visible;

    FbTk::SignalTracker m_tracker;
};

#endif