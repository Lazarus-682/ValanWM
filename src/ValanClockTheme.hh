#ifndef VALANCLOCKTHEME_HH
#define VALANCLOCKTHEME_HH

#include "FbTk/Theme.hh"
#include "FbTk/Color.hh"
#include "FbTk/Util.hh"
#include "FbTk/Font.hh"

class ValanClockTheme : public FbTk::Theme {
  public:
    const FbTk::Font &font() const {
        return *m_font;
    }
    explicit ValanClockTheme(int screen_num);

    void reconfigTheme() override;
    bool fallback(FbTk::ThemeItem_base &item) override;

    const FbTk::Color &faceColor() const {
        return *m_face_color;
    }

    const FbTk::Color &handColor() const {
        return *m_hand_color;
    }

    const FbTk::Color &secondColor() const {
        return *m_second_color;
    }

    const FbTk::Color &tickColor() const {
        return *m_tick_color;
    }

    const FbTk::Color &borderColor() const {
        return *m_border_color;
    }

    int secondWidth() const {
        return FbTk::Util::clamp(*m_second_width, 1, 8);
    }

    bool showSeconds() const {
        return *m_show_seconds;
    }

  private:
    FbTk::ThemeItem<FbTk::Color> m_face_color;
    FbTk::ThemeItem<FbTk::Color> m_hand_color;
    FbTk::ThemeItem<FbTk::Color> m_second_color;
    FbTk::ThemeItem<FbTk::Color> m_tick_color;
    FbTk::ThemeItem<FbTk::Color> m_border_color;

    FbTk::ThemeItem<int> m_second_width;
    FbTk::ThemeItem<bool> m_show_seconds;
    FbTk::ThemeItem<FbTk::Font> m_font;
};

#endif