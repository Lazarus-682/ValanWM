#include <gio/gdesktopappinfo.h>

#include "ValanApplicationMenu.hh"
#include "FbMenu.hh"
#include "MenuCreator.hh"
#include "FbTk/Command.hh"
#include "FbTk/I18n.hh"
#include "FbTk/RefCount.hh"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace {

class LaunchApplication: public FbTk::Command<void> {
public:
    LaunchApplication(GAppInfo *app, const std::string &display):
        m_app(G_APP_INFO(g_object_ref(app))), m_display(display) { }

    ~LaunchApplication() override { g_object_unref(m_app); }

    void execute() override {
        GAppLaunchContext *context = g_app_launch_context_new();
        g_app_launch_context_setenv(context, "DISPLAY", m_display.c_str());
        GError *error = nullptr;
        if (!g_app_info_launch(m_app, nullptr, context, &error) && error) {
            std::cerr << "ValanWM: " << g_app_info_get_display_name(m_app)
                      << ": " << error->message << '\n';
            g_error_free(error);
        }
        g_object_unref(context);
    }

private:
    GAppInfo *m_app;
    std::string m_display;
};

struct ApplicationGroup {
    FbTk::FbString label;
    const char *categories[3];
    std::vector<GAppInfo *> apps;
};

} // namespace

void insertValanApplicationMenu(FbTk::Menu &parent, BScreen &screen,
                                const FbTk::FbString &label) {
    _FB_USES_NLS;
    ApplicationGroup groups[] = {
        { _FB_XTEXT(Menu, AppGraphics, "Graphics", "Application category"), {";Graphics;"}, {} },
        { _FB_XTEXT(Menu, AppNetwork, "Internet", "Application category"), {";Network;"}, {} },
        { _FB_XTEXT(Menu, AppOffice, "Office", "Application category"), {";Office;"}, {} },
        { _FB_XTEXT(Menu, AppMultimedia, "Sound & Video", "Application category"),
          {";AudioVideo;", ";Audio;", ";Video;"}, {} },
        { _FB_XTEXT(Menu, AppGames, "Games", "Application category"), {";Game;"}, {} },
        { _FB_XTEXT(Menu, AppSystem, "System", "Application category"), {";System;", ";Settings;"}, {} },
        { _FB_XTEXT(Menu, AppDevelopment, "Development", "Application category"), {";Development;"}, {} },
        { _FB_XTEXT(Menu, AppEducation, "Education & Science", "Application category"),
          {";Education;", ";Science;"}, {} },
        { _FB_XTEXT(Menu, AppUtilities, "Accessories", "Application category"), {";Utility;"}, {} },
        { _FB_XTEXT(Menu, AppOther, "Other", "Application category"), {}, {} }
    };

    const auto free_apps = [](GList *apps) { g_list_free_full(apps, g_object_unref); };
    const std::unique_ptr<GList, decltype(free_apps)> installed(g_app_info_get_all(), free_apps);
    auto other = std::end(groups) - 1;
    for (GList *entry = installed.get(); entry; entry = entry->next) {
        auto *app = G_APP_INFO(entry->data);
        if (!g_app_info_should_show(app))
            continue;
        const char *name = g_app_info_get_display_name(app);
        if (!name || !*name)
            continue;

        const char *value = G_IS_DESKTOP_APP_INFO(app) ?
            g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(app)) : nullptr;
        const std::string categories = ";" + std::string(value ? value : "") + ';';
        auto group = std::find_if(std::begin(groups), other, [&](const ApplicationGroup &candidate) {
            return std::any_of(std::begin(candidate.categories), std::end(candidate.categories),
                [&](const char *key) { return key && categories.find(key) != std::string::npos; });
        });
        group->apps.push_back(app);
    }

    std::string display = DisplayString(parent.fbwindow().display());
    const auto suffix = display.find('.', display.rfind(':'));
    if (suffix != std::string::npos)
        display.erase(suffix);
    display += '.' + std::to_string(parent.screenNumber());

    std::unique_ptr<FbMenu> applications(MenuCreator::createMenu(label, screen));
    for (auto &group : groups) {
        if (group.apps.empty())
            continue;
        std::stable_sort(group.apps.begin(), group.apps.end(), [](GAppInfo *left, GAppInfo *right) {
            return g_utf8_collate(g_app_info_get_display_name(left), g_app_info_get_display_name(right)) < 0;
        });

        std::unique_ptr<FbMenu> submenu(MenuCreator::createMenu(group.label, screen));
        for (auto *app : group.apps) {
            FbTk::RefCount<FbTk::Command<void>> command(new LaunchApplication(app, display));
            submenu->insertCommand(g_app_info_get_display_name(app), command);
        }
        submenu->updateMenu();
        applications->insertSubmenu(group.label, submenu.release());
    }

    if (applications->numberOfItems() != 0) {
        applications->updateMenu();
        parent.insertSubmenu(label, applications.release());
    }
}
