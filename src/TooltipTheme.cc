#include "TooltipTheme.hh"

TooltipTheme::TooltipTheme(int screen_num)
    : FbTk::Theme(screen_num),

      m_texture(*this, "tooltip", "Tooltip"),

      m_text_color(*this, "tooltip.textColor",
                   "Tooltip.TextColor"),

      m_font(*this, "tooltip.font",
             "Tooltip.Font"),

      m_shape_type(*this, "tooltip.shape",
                   "Tooltip.Shape"),

      m_padding(*this, "tooltip.padding",
                "Tooltip.Padding") {

    FbTk::ThemeManager::instance().loadTheme(*this);
}

void TooltipTheme::reconfigTheme() {
    // Values are read directly by TooltipWindow.
}

bool TooltipTheme::fallback(FbTk::ThemeItem_base &item) {

    if (&item == &m_texture) {

        return FbTk::ThemeManager::instance().loadItem(
            item, "toolbar", "Toolbar");

    } else if (&item == &m_text_color) {

        item.setFromString("#F4DDA0");

    } else if (&item == &m_font) {

        item.setFromString("sans:pixelsize=14");

    } else if (&item == &m_shape_type) {

        item.setFromString("roundboth");

    } else if (&item == &m_padding) {

        item.setFromString("5");

    } else {

        return false;
    }

    return true;
}