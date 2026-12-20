// MenuTheme.cc for FbTk
// Copyright (c) 2002 - 2006 Henrik Kinnunen (fluxgen at fluxbox dot org)
// 
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.

#include "MenuTheme.hh"

#include "Color.hh"
#include "Texture.hh"
#include "Font.hh"
#include "App.hh"
#include "StringUtil.hh"
#include "Util.hh"

#ifdef HAVE_CSTDIO
  #include <cstdio>
#else
  #include <stdio.h>
#endif
#include <algorithm>

namespace FbTk {

MenuTheme::MenuTheme(int screen_num,
                     const std::string &prefix,
                     const std::string &altprefix):
    FbTk::Theme(screen_num),
    m_prefix(prefix),
    m_altprefix(altprefix), 
    t_text(*this, prefix + ".title.textColor", altprefix + ".Title.TextColor"),
    f_text(*this, prefix + ".frame.textColor", altprefix + ".Frame.TextColor"),
    h_text(*this, prefix + ".hilite.textColor", altprefix + ".Hilite.TextColor"),
    d_text(*this, prefix + ".frame.disableColor", altprefix + ".Frame.DisableColor"),
    u_text(*this, prefix + ".frame.underlineColor", altprefix + ".Frame.UnderlineColor"),
    m_label_text(*this, prefix + ".frame.labelColor", altprefix + ".Frame.LabelColor"),
    title(*this, prefix + ".title", altprefix + ".Title"),
    frame(*this, prefix + ".frame", altprefix + ".Frame"),
    hilite(*this, prefix + ".hilite", altprefix + ".Hilite"),
    m_hilite_shape(*this,
               prefix + ".hilite.shape",
               altprefix + ".Hilite.Shape"),
    m_hilite_bevel_width(*this,
                    prefix + ".hilite.bevelWidth",
                    altprefix + ".Hilite.BevelWidth"),
    titlefont(*this, prefix + ".title.font", altprefix + ".Title.Font"),
    framefont(*this, prefix + ".frame.font", altprefix + ".Frame.Font"),
    hilitefont(*this, prefix + ".hilite.font", altprefix + ".Hilite.Font"),
    framefont_justify(*this, prefix + ".frame.justify", altprefix + ".Frame.Justify"),
    hilitefont_justify(*this, prefix + ".hilite.justify", altprefix + ".Hilite.Justify"),
    titlefont_justify(*this, prefix + ".title.justify", altprefix + ".Title.Justify"),
    bullet_pos(*this, prefix + ".bullet.position", altprefix + ".Bullet.Position"),
    m_bullet(*this, prefix + ".bullet", altprefix + ".Bullet"),
    m_shapeplace(*this, prefix + ".roundCorners", altprefix + ".RoundCorners"),
    m_title_height(*this, prefix + ".titleHeight", altprefix + ".TitleHeight"),
    m_item_height(*this, prefix + ".itemHeight", altprefix + ".ItemHeight"),
    m_border_width(*this, prefix + ".borderWidth", altprefix + ".BorderWidth"),
    m_bevel_width(*this, prefix + ".bevelWidth", altprefix + ".BevelWidth"),
    m_border_color(*this, prefix + ".borderColor", altprefix + ".BorderColor"),
    m_bullet_pixmap(*this, prefix + ".submenu.pixmap", altprefix + ".Submenu.Pixmap"),
    m_selected_pixmap(*this, prefix + ".selected.pixmap", altprefix + ".Selected.Pixmap"),
    m_unselected_pixmap(*this, prefix + ".unselected.pixmap", altprefix + ".Unselected.Pixmap"),
    m_hl_bullet_pixmap(*this, prefix + ".hilite.submenu.pixmap", altprefix + ".Hilite.Submenu.Pixmap"),
    m_hl_selected_pixmap(*this, prefix + ".hilite.selected.pixmap", altprefix + ".Hilite.Selected.Pixmap"),
    m_hl_unselected_pixmap(*this, prefix + ".hilite.unselected.pixmap", altprefix + ".Hilite.Unselected.Pixmap"),
    m_display(FbTk::App::instance()->display()),
    t_text_gc(RootWindow(m_display, screen_num)),
    f_text_gc(RootWindow(m_display, screen_num)),
    u_text_gc(RootWindow(m_display, screen_num)),
    h_text_gc(RootWindow(m_display, screen_num)),
    d_text_gc(RootWindow(m_display, screen_num)),
    hilite_gc(RootWindow(m_display, screen_num)),
    m_label_text_gc(RootWindow(m_display, screen_num)),
    m_alpha(255),
    m_delay(0), // no delay as default
    m_real_title_height(*m_title_height),
    m_real_item_height(*m_item_height)
{
    // set default values
    *m_border_width = 0;
    *m_bevel_width = 0;
    *m_border_width = 0;
    *m_shapeplace = FbTk::Shape::NONE;

    ThemeManager::instance().loadTheme(*this);
    reconfigTheme();
}

MenuTheme::~MenuTheme() {

}

void MenuTheme::reconfigTheme() {
    *m_hilite_bevel_width =
        Util::clamp(*m_hilite_bevel_width, 0, 3);
    // clamp to "normal" size
    *m_bevel_width = Util::clamp(*m_bevel_width, 0, THEME_MAX_SIZE);
    *m_border_width = Util::clamp(*m_border_width, 0, THEME_MAX_SIZE);
    *m_title_height = Util::clamp(*m_title_height, 1, THEME_MAX_SIZE);
    *m_item_height = Util::clamp(*m_item_height, 0, THEME_MAX_SIZE);

    // a big font raises the heights past the style values, so clamp
    // the result too; Menu multiplies it by the row count
    const int pad = 2 * *m_bevel_width;
    const int item_font_h = std::max(frameFont().height(), hiliteFont().height());
    const int title_font_h = titleFont().height();
    m_real_item_height = std::max(std::max(pad + 1, *m_item_height),
                                  item_font_h + pad);
    m_real_item_height = Util::clamp(m_real_item_height, 1, THEME_MAX_SIZE);
    m_real_title_height = std::max(std::max(pad + 1, *m_title_height),
                                   title_font_h + pad);
    m_real_title_height = Util::clamp(m_real_title_height, 1, THEME_MAX_SIZE);

    unsigned int item_pm_height = itemHeight();

    m_bullet_pixmap->scale(item_pm_height, item_pm_height);
    m_selected_pixmap->scale(item_pm_height, item_pm_height);
    m_unselected_pixmap->scale(item_pm_height, item_pm_height);

    m_hl_bullet_pixmap->scale(item_pm_height, item_pm_height);
    m_hl_selected_pixmap->scale(item_pm_height, item_pm_height);
    m_hl_unselected_pixmap->scale(item_pm_height, item_pm_height);

    t_text_gc.setForeground(*t_text);
    f_text_gc.setForeground(*f_text);
    u_text_gc.setForeground(*u_text);
    h_text_gc.setForeground(*h_text);
    d_text_gc.setForeground(*d_text);
    m_label_text_gc.setForeground(*m_label_text);
    hilite_gc.setForeground(hilite->color());
}

bool MenuTheme::fallback(ThemeItem_base &item) {
    auto &manager = ThemeManager::instance();

    const std::string suffix =
        item.name().substr(m_prefix.size());

    const std::string altsuffix =
        item.altName().substr(m_altprefix.size());

    if (suffix == ".frame.labelColor") {
        if (manager.loadItem(item,
                             m_prefix + ".frame.textColor",
                             m_altprefix + ".Frame.TextColor"))
            return true;
    }

    if (suffix == ".hilite.font") {
        if (manager.loadItem(item,
                             m_prefix + ".frame.font",
                             m_altprefix + ".Frame.Font"))
            return true;
    }

    if (suffix == ".hilite.justify") {
        if (manager.loadItem(item,
                             m_prefix + ".frame.justify",
                             m_altprefix + ".Frame.Justify"))
            return true;
    }

    // Inherit resources from the ordinary menu theme.
    if (m_prefix != "menu") {
        if (manager.loadItem(item,
                             "menu" + suffix,
                             "Menu" + altsuffix))
            return true;
    }

    if (suffix == ".frame.labelColor") {
        return manager.loadItem(item,
                                "menu.frame.textColor",
                                "Menu.Frame.TextColor");
    }

    if (suffix == ".hilite.bevelWidth") {
        *m_hilite_bevel_width = 1;
        return true;
    }

    if (suffix == ".hilite.shape") {
        *m_hilite_shape = "none";
        return true;
    }

    if (suffix == ".borderWidth") {
        return manager.loadItem(item,
                                "borderWidth", "BorderWidth");
    }

    if (suffix == ".borderColor") {
        return manager.loadItem(item,
                                "borderColor", "BorderColor");
    }

    if (suffix == ".bevelWidth") {
        return manager.loadItem(item,
                                "bevelWidth", "BevelWidth");
    }

    if (suffix == ".hilite.font") {
        return manager.loadItem(item,
                                "menu.frame.font",
                                "Menu.Frame.Font");
    }

    if (suffix == ".hilite.justify") {
        return manager.loadItem(item,
                                "menu.frame.justify",
                                "Menu.Frame.Justify");
    }

    return false;
}


template <>
void ThemeItem<MenuTheme::BulletType>::setDefaultValue() {
    m_value = MenuTheme::EMPTY;
}

template <>
void ThemeItem<MenuTheme::BulletType>::setFromString(const char *str) {

    // do nothing
    if (StringUtil::strcasestr(str, "empty") != 0)
        m_value = MenuTheme::EMPTY;
    else if (StringUtil::strcasestr(str, "square") != 0)
        m_value = MenuTheme::SQUARE;
    else if (StringUtil::strcasestr(str, "triangle") != 0)
        m_value = MenuTheme::TRIANGLE;
    else if (StringUtil::strcasestr(str, "diamond") != 0)
        m_value = MenuTheme::DIAMOND;
    else
        setDefaultValue();
}

template <>
void ThemeItem<MenuTheme::BulletType>::load(const std::string *name, const std::string *altname) {
    // do nothing, we don't have anything extra to load
}

} // end namespace  FbTk
