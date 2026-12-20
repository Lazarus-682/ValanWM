#include "ValanCalendarTheme.hh"

ValanCalendarTheme::ValanCalendarTheme(int screen_num)
    : FbTk::Theme(screen_num),

      m_background_color(*this, "valan.calendar.backgroundColor",
                         "Valan.Calendar.BackgroundColor"),

      m_border_color(*this, "valan.calendar.borderColor",
                     "Valan.Calendar.BorderColor"),

      m_heading_color(*this, "valan.calendar.headingColor",
                      "Valan.Calendar.HeadingColor"),

      m_day_color(*this, "valan.calendar.dayColor", "Valan.Calendar.DayColor"),

      m_holiday_color(*this, "valan.calendar.holidayColor",
                      "Valan.Calendar.HolidayColor"),

      m_nameday_color(*this, "valan.calendar.nameDayColor",
                      "Valan.Calendar.NameDayColor"),

      m_today_background_color(*this, "valan.calendar.todayBackgroundColor",
                               "Valan.Calendar.TodayBackgroundColor"),

      m_today_text_color(*this, "valan.calendar.todayTextColor",
                         "Valan.Calendar.TodayTextColor"),

      m_inactive_color(*this, "valan.calendar.inactiveColor",
                       "Valan.Calendar.InactiveColor"),

      m_grid_color(*this, "valan.calendar.gridColor",
                   "Valan.Calendar.GridColor"),
      m_moon_light_color(*this, "valan.calendar.moon.lightColor",
                         "Valan.Calendar.Moon.LightColor"),

      m_moon_dark_color(*this, "valan.calendar.moon.darkColor",
                        "Valan.Calendar.Moon.DarkColor"),

      m_moon_border_color(*this, "valan.calendar.moon.borderColor",
                          "Valan.Calendar.Moon.BorderColor"),

      m_moon_size(*this, "valan.calendar.moon.size",
                  "Valan.Calendar.Moon.Size"),

      m_moon_visible(*this, "valan.calendar.moon.visible",
                     "Valan.Calendar.Moon.Visible"),

      m_star_color(*this, "valan.calendar.star.color",
                   "Valan.Calendar.Star.Color"),

      m_star_size(*this, "valan.calendar.star.size",
                  "Valan.Calendar.Star.Size"),

      m_star_visible(*this, "valan.calendar.star.visible",
                     "Valan.Calendar.Star.Visible"),

      m_heading_font(*this, "valan.calendar.headingFont",
                     "Valan.Calendar.HeadingFont"),

      m_day_font(*this, "valan.calendar.dayFont", "Valan.Calendar.DayFont"),

      m_note_font(*this, "valan.calendar.noteFont", "Valan.Calendar.NoteFont") {

    FbTk::ThemeManager::instance().loadTheme(*this);
}

void ValanCalendarTheme::reconfigTheme() {
    // Values are read directly by ValanCalendar.
}

bool ValanCalendarTheme::fallback(FbTk::ThemeItem_base &item) {

    if (&item == &m_background_color)
        item.setFromString("#101010");

    else if (&item == &m_border_color)
        item.setFromString("#D4AF37");

    else if (&item == &m_heading_color)
        item.setFromString("#D4AF37");

    else if (&item == &m_day_color)
        item.setFromString("#D4AF37");

    else if (&item == &m_holiday_color)
        item.setFromString("#FF4545");

    else if (&item == &m_nameday_color)
        item.setFromString("#F4DE8B");

    else if (&item == &m_today_background_color)
        item.setFromString("#38A9FF");

    else if (&item == &m_today_text_color)
        item.setFromString("#101010");

    else if (&item == &m_inactive_color)
        item.setFromString("#666666");

    else if (&item == &m_grid_color)
        item.setFromString("#51462B");
    else if (&item == &m_moon_light_color)
        item.setFromString("#F4DDA0");

    else if (&item == &m_moon_dark_color)
        item.setFromString("#101010");

    else if (&item == &m_moon_border_color)
        item.setFromString("#B08D57");

    else if (&item == &m_moon_size)
        item.setFromString("20");

    else if (&item == &m_moon_visible)
        item.setFromString("true");
    else if (&item == &m_star_color)
        item.setFromString("#D4AF37");

    else if (&item == &m_star_size)
        item.setFromString("14");

    else if (&item == &m_star_visible)
        item.setFromString("true");
    else if (&item == &m_heading_font)
        item.setFromString("sans:pixelsize=28:weight=bold");

    else if (&item == &m_day_font)
        item.setFromString("sans:pixelsize=22");

    else if (&item == &m_note_font)
        item.setFromString("sans:pixelsize=16");

    else
        return false;

    return true;
}