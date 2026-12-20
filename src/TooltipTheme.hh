#ifndef TOOLTIPTHEME_HH
#define TOOLTIPTHEME_HH

#include "FbTk/Theme.hh"
#include "FbTk/Texture.hh"
#include "FbTk/Color.hh"
#include "FbTk/Font.hh"

#include <string>
#include <algorithm>

class TooltipTheme : public FbTk::Theme {
  public:
    explicit TooltipTheme(int screen_num);

    void reconfigTheme() override;
    bool fallback(FbTk::ThemeItem_base &item) override;

    const FbTk::Texture &texture() const {
        return *m_texture;
    }

    const FbTk::Color &textColor() const {
        return *m_text_color;
    }

    const FbTk::Font &font() const {
        return *m_font;
    }

    const std::string &shapeType() const {
        return *m_shape_type;
    }

    int padding() const {
        return std::max(0, std::min(32, *m_padding));
    }

  private:
    FbTk::ThemeItem<FbTk::Texture> m_texture;
    FbTk::ThemeItem<FbTk::Color> m_text_color;
    FbTk::ThemeItem<FbTk::Font> m_font;
    FbTk::ThemeItem<std::string> m_shape_type;
    FbTk::ThemeItem<int> m_padding;
};

#endif