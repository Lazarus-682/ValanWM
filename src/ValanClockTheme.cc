#include "ValanClockTheme.hh"

ValanClockTheme::ValanClockTheme(int screen_num)
    : FbTk::Theme(screen_num),

      m_face_color(*this, "valan.clock.faceColor", "Valan.Clock.FaceColor"),

      m_hand_color(*this, "valan.clock.handColor", "Valan.Clock.HandColor"),

      m_second_color(*this, "valan.clock.secondColor",
                     "Valan.Clock.SecondColor"),

      m_tick_color(*this, "valan.clock.tickColor", "Valan.Clock.TickColor"),

      m_border_color(*this, "valan.clock.borderColor",
                     "Valan.Clock.BorderColor"),

      m_second_width(*this, "valan.clock.secondWidth",
                     "Valan.Clock.SecondWidth"),

      m_show_seconds(*this, "valan.clock.showSeconds",
                     "Valan.Clock.ShowSeconds"),

      m_font(*this, "valan.clock.font", "Valan.Clock.Font") {

    FbTk::ThemeManager::instance().loadTheme(*this);
}

void ValanClockTheme::reconfigTheme() {
    // Values are read directly by ValanClock.
}

bool ValanClockTheme::fallback(FbTk::ThemeItem_base &item) {

    if (&item == &m_face_color) {
        item.setFromString("#101010");

    } else if (&item == &m_hand_color) {
        item.setFromString("#D4AF37");

    } else if (&item == &m_second_color) {
        item.setFromString("#FF4545");

    } else if (&item == &m_tick_color) {
        item.setFromString("#D4AF37");

    } else if (&item == &m_border_color) {
        item.setFromString("#D4AF37");

    } else if (&item == &m_second_width) {
        item.setFromString("1");

    } else if (&item == &m_show_seconds) {
        item.setFromString("true");

    } else if (&item == &m_font) {
        item.setFromString("sans:pixelsize=12");

    } else {
        return false;
    }

    return true;
}