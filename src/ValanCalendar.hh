#ifndef VALANCALENDAR_HH
#define VALANCALENDAR_HH

#include "FbTk/FbWindow.hh"
#include "FbTk/EventHandler.hh"
#include "FbTk/Font.hh"
#include "ValanNameDays.hh"
#include "ValanNotes.hh"
#include "ValanCalendarTheme.hh"
#include <ctime>
#include <memory>
#include <string>

class ValanCalendar : public FbTk::EventHandler {
  public:
    explicit ValanCalendar(int screen);
    ~ValanCalendar();

    void toggle(const FbTk::FbWindow &anchor);
    void hide();

    void exposeEvent(XExposeEvent &event) override;
    void buttonPressEvent(XButtonEvent &event) override;
    void motionNotifyEvent(XMotionEvent &event) override;
    void leaveNotifyEvent(XCrossingEvent &event) override;
    void renderTheme();

  private:
  class NoteEditor;
    ValanNameDays m_namedays;
    ValanNotes m_notes;
    std::string m_notes_filename;
    void redraw();
    void changeMonth(int delta);
    void hideCalendarTooltip();
    int moonRadius() const;
    int dateAt(int x, int y, std::tm &day) const;
    FbTk::FbWindow m_window;

    Display *m_display;
    GC m_gc;

    ValanCalendarTheme m_theme;

    int m_year;
    int m_month;
    int m_width;
    int m_height;

    int m_cell_width;
    int m_cell_height;
    int m_week_rows;
    void updateCalendarGeometry();

    int m_grid_x;
    int m_grid_y;
    bool m_visible;
    int m_hovered_symbol;
    std::unique_ptr<NoteEditor> m_note_editor;
};

#endif