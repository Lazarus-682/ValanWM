// SPDX-License-Identifier: MIT
#include "Screen.hh"
#include "ScreenPlacement.hh"
#include "FbMenu.hh"
#include "Layer.hh"
#include "ValanInfoItem.hh"
#include "FbTk/I18n.hh"
#include "FbTk/MenuSeparator.hh"
#include "FbTk/SimpleCommand.hh"
#include "version.h"

#include <sstream>

namespace {
const char *architecture() {
#if defined(__x86_64__)
    return "amd64";
#elif defined(__i386__)
    return "i386";
#elif defined(__aarch64__)
    return "arm64";
#elif defined(__arm__)
    return "ARM";
#else
    return sizeof(void*) == 8 ? "64-bit" : "32-bit";
#endif
}
}

void BScreen::showValanAbout() {
    _FB_USES_NLS;
    FbTk::Menu::hideShownMenu();

    if (!m_about_theme) {
        m_about_theme.reset(new FbTk::MenuTheme(screenNumber(), "valan.help", "Valan.Help"));
    } else {
        // Refresh font-dependent geometry after a style change.
        m_about_theme->reconfigTheme();
    }

    if (!m_about_menu) {
        m_about_menu.reset(new FbMenu(*m_about_theme, imageControl(),
                                      *layerManager().getLayer(ResourceLayer::MENU)));
        m_about_menu->setLabel(_FB_XTEXT(ValanAbout, Title, "About ValanWM", "About window title"));
        const auto line = [this](const FbTk::FbString &text) {
            m_about_menu->insertItem(new ValanInfoItem(text));
        };

        line("ValanWM " __fluxbox_version);
        line(_FB_XTEXT(ValanAbout, Description, "Window manager for X11", "Program description"));
        m_about_menu->insertItem(new FbTk::MenuSeparator);
        line(_FB_XTEXT(ValanAbout, Authors, "© 2026 Mikael Öhlin and contributors", "Copyright"));
        line(_FB_XTEXT(ValanAbout, Base, "Based on Fluxbox © 2001-2015 Fluxbox Team", "Upstream credit"));
        line(_FB_XTEXT(ValanAbout, License, "Code license: MIT (Expat)", "Source code license"));
        m_about_menu->insertItem(new FbTk::MenuSeparator);
        line(_FB_XTEXT(ValanAbout, Arch, "Architecture", "Target architecture") + ": " + architecture());
        std::ostringstream compiler;
        compiler << _FB_XTEXT(Common, Compiler, "Compiler", "Compiler name")
                 << ": " << __fluxbox_compiler << " " << __fluxbox_compiler_version;
        line(compiler.str());
        line(_FB_XTEXT(ValanAbout, Date, "Build date", "Build date") + ": " + __DATE__);
        m_about_menu->insertItem(new FbTk::MenuSeparator);
        FbTk::RefCount<FbTk::Command<void>> close(
            new FbTk::SimpleCommand<BScreen>(*this, &BScreen::hideValanAbout));
        m_about_menu->insertCommand(_FB_XTEXT(Windowmenu, Close, "Close", "Close the menu"), close);
    }

    const int head = getCurrHead();
    const int w = getHeadWidth(head), h = getHeadHeight(head);
    m_about_menu->setScreen(getHeadX(head), getHeadY(head), w, h);
    m_about_menu->reconfigure();
    // The placement routine takes the centre of the title as its anchor.
    const int offset = static_cast<int>(m_about_menu->height()) -
                       static_cast<int>(m_about_menu->titleWindow().height());
    placementStrategy().placeAndShowMenu(*m_about_menu, getHeadX(head) + w / 2,
                                        getHeadY(head) + (h - offset) / 2, false);
}

void BScreen::hideValanAbout() {
    if (m_about_menu)
        m_about_menu->hide(true);
}
