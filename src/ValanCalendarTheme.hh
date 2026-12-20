#ifndef VALANCALENDARTHEME_HH
#define VALANCALENDARTHEME_HH

#include "FbTk/Theme.hh"
#include "FbTk/Color.hh"
#include "FbTk/Font.hh"

class ValanCalendarTheme : public FbTk::Theme {
  public:
    explicit ValanCalendarTheme(int screen_num);

    void reconfigTheme() override;
    bool fallback(FbTk::ThemeItem_base &item) override;

    const FbTk::Color &backgroundColor() const {
        return *m_background_color;
    }

    const FbTk::Color &borderColor() const {
        return *m_border_color;
    }

    const FbTk::Color &headingColor() const {
        return *m_heading_color;
    }

    const FbTk::Color &dayColor() const {
        return *m_day_color;
    }

    const FbTk::Color &holidayColor() const {
        return *m_holiday_color;
    }

    const FbTk::Color &nameDayColor() const {
        return *m_nameday_color;
    }

    const FbTk::Color &todayBackgroundColor() const {
        return *m_today_background_color;
    }

    const FbTk::Color &todayTextColor() const {
        return *m_today_text_color;
    }

    const FbTk::Color &inactiveColor() const {
        return *m_inactive_color;
    }

    const FbTk::Color &gridColor() const {
        return *m_grid_color;
    }

    const FbTk::Font &headingFont() const {
        return *m_heading_font;
    }

    const FbTk::Font &dayFont() const {
        return *m_day_font;
    }

    FbTk::Font &noteFont() {
        return *m_note_font;
    }

    const FbTk::Font &noteFont() const {
        return *m_note_font;
    }
    const FbTk::Color &moonLightColor() const {
        return *m_moon_light_color;
    }

    const FbTk::Color &moonDarkColor() const {
        return *m_moon_dark_color;
    }

    const FbTk::Color &moonBorderColor() const {
        return *m_moon_border_color;
    }

    int moonSize() const {
        return *m_moon_size;
    }

    bool moonVisible() const {
        return *m_moon_visible;
    }

    const FbTk::Color &starColor() const {
        return *m_star_color;
    }

    int starSize() const {
        return *m_star_size;
    }

    bool starVisible() const {
        return *m_star_visible;
    }

  private:
    FbTk::ThemeItem<FbTk::Color> m_background_color;
    FbTk::ThemeItem<FbTk::Color> m_border_color;
    FbTk::ThemeItem<FbTk::Color> m_heading_color;
    FbTk::ThemeItem<FbTk::Color> m_day_color;
    FbTk::ThemeItem<FbTk::Color> m_holiday_color;
    FbTk::ThemeItem<FbTk::Color> m_nameday_color;
    FbTk::ThemeItem<FbTk::Color> m_today_background_color;
    FbTk::ThemeItem<FbTk::Color> m_today_text_color;
    FbTk::ThemeItem<FbTk::Color> m_inactive_color;
    FbTk::ThemeItem<FbTk::Color> m_grid_color;
    FbTk::ThemeItem<FbTk::Color> m_moon_light_color;
    FbTk::ThemeItem<FbTk::Color> m_moon_dark_color;
    FbTk::ThemeItem<FbTk::Color> m_moon_border_color;

    FbTk::ThemeItem<int> m_moon_size;
    FbTk::ThemeItem<bool> m_moon_visible;
    FbTk::ThemeItem<FbTk::Color> m_star_color;
    FbTk::ThemeItem<int> m_star_size;
    FbTk::ThemeItem<bool> m_star_visible;

    FbTk::ThemeItem<FbTk::Font> m_heading_font;
    FbTk::ThemeItem<FbTk::Font> m_day_font;
    FbTk::ThemeItem<FbTk::Font> m_note_font;
};

#endif