#ifndef VALANDATE_HH
#define VALANDATE_HH

#include "ToolbarItem.hh"
#include "FbTk/Font.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/Timer.hh"
#include "ValanCalendar.hh"
#include <string>

class ValanDate : public ToolbarItem, public FbTk::EventHandler {
  public:
    unsigned int preferredThickness() const override {
        return 96;
    }
    explicit ValanDate(const FbTk::FbWindow &parent);
    ~ValanDate();

    void move(int x, int y) override;
    void resize(unsigned int w, unsigned int h) override;

    void moveResize(int x, int y, unsigned int w, unsigned int h) override;

    void show() override;
    void hide() override;

    unsigned int width() const override;
    unsigned int preferredLength(FbTk::Orientation orient, unsigned int thickness) const override;
    unsigned int preferredWidth() const override;
    unsigned int height() const override;
    unsigned int preferredHeight(unsigned int thickness) const override;
    unsigned int borderWidth() const override;

    void renderTheme(int alpha) override;
    void parentMoved() override;
    void updateSizing() override;

    void exposeEvent(XExposeEvent &event) override;
    void buttonPressEvent(XButtonEvent &event) override;

  private:
    void updateDate();
    void redraw();

    FbTk::FbWindow m_window;
    FbTk::Timer m_timer;

    Display *m_display;
    GC m_gc;
    XFontStruct *m_font;
    FbTk::Font m_large_font{nullptr};
    unsigned int m_loaded_size = 0;

    unsigned long m_black;
    unsigned long m_gold;

    std::string m_weekday;
    std::string m_date;
    std::string m_week;

    bool m_visible;
    ValanCalendar m_calendar;
};

#endif