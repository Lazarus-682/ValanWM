#include "ValanSigil.hh"
#include "FbMenu.hh"

#include "Screen.hh"

#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/FbString.hh"
#include "FbTk/Color.hh"
#include "FbTk/I18n.hh"
#include "FbTk/MenuItem.hh"
#include "FbTk/GContext.hh"
#include "FbTk/MenuSeparator.hh"
#include "FbTk/MenuTheme.hh"
#include "FbTk/SimpleCommand.hh"
#include "Layer.hh"
#include "FbTk/MultLayers.hh"

#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <cmath>
#include <algorithm>
#include <vector>

// The base menu owns the visible rows and the fixed navigation commands.
// Keep the full text separately so a page never needs a second column.
class ValanHelpMenu final : public FbMenu {
    class Row final : public FbTk::MenuItem {
    public:
        explicit Row(const unsigned int &width): m_width(width) {
            setEnabled(false);
        }
        unsigned int width(const FbTk::ThemeProxy<FbTk::MenuTheme> &) const override {
            return m_width;
        }
    protected:
        const FbTk::GContext &textGC(const FbTk::MenuTheme &theme) const override {
            return theme.frameTextGC();
        }
    private:
        const unsigned int &m_width;
    };

public:
    explicit ValanHelpMenu(BScreen &screen, FbTk::MenuTheme &style):
        FbMenu(style, screen.imageControl(),
               *screen.layerManager().getLayer(ResourceLayer::MENU)),
        m_screen(screen), m_gold("#D4AF37", screen.screenNumber()),
        m_dark("#241D11", screen.screenNumber()) { }

    void addLine(const FbTk::FbString &text) { m_source.push_back(text); }

    void popup(int px, int py) {
        FbTk::Menu::hideShownMenu();
        m_head = m_screen.getHead(px, py);
        m_first = 0;
        m_grab = -1;
        reconfigure();
        const int border = 2 * fbwindow().borderWidth();
        const int left = m_screen.maxLeft(m_head);
        const int top = m_screen.maxTop(m_head);
        const int right = m_screen.maxRight(m_head);
        const int bottom = m_screen.maxBottom(m_head);
        move(std::max(left, std::min(px - int(width()) / 2,
                                     right - int(width()) - border)),
             std::max(top, std::min(py - int(theme()->titleHeight(true)) / 2,
                                    bottom - int(height()) - border)));
        show();
        grabInputFocus();
    }

    void updateMenu() override {
        if (m_head >= 0 && !m_source.empty()) {
            const int w = int(m_screen.maxRight(m_head)) - int(m_screen.maxLeft(m_head));
            const int h = int(m_screen.maxBottom(m_head)) - int(m_screen.maxTop(m_head));
            const int bw = theme()->borderWidth();
            const int ih = std::max(1, int(theme()->itemHeight()));
            const int th = theme()->titleHeight(true);
            const int footer = int(numberOfItems()) - m_rows;
            const int space = std::max(1, w - 2 * bw);
            setScreen(m_screen.maxLeft(m_head), m_screen.maxTop(m_head),
                      space, std::max(1, h));
            // Menu::updateMenu reserves one extra row when counting columns.
            const int capacity = std::max(1, (h - th - 3 * bw) / ih - 1 - footer);
            wrap(space, ih);
            const int rows = std::min(capacity, int(m_lines.size()));
            while (m_rows > rows)
                remove(--m_rows);
            while (m_rows < rows) {
                insertItem(new Row(m_width), m_rows);
                ++m_rows;
            }
            m_first = std::min(m_first, limit());
            setLabels();
        }
        FbMenu::updateMenu();
    }

    void buttonPressEvent(XButtonEvent &e) override {
        if (e.button == Button4 || e.button == Button5) {
            scroll(m_first + (e.button == Button4 ? -1 : 1));
            return;
        }
        if (e.button == Button1 && e.window == frameWindow().window() &&
            limit() && e.x >= int(width()) - 18 && e.y >= 0 && e.y < track()) {
            const int offset = e.y - thumbTop();
            m_grab = -2; // swallow the release even after a page jump
            if (offset < 0 || offset >= thumb())
                scroll(m_first + (offset < 0 ? -m_rows : m_rows));
            else
                m_grab = offset;
            return;
        }
        FbMenu::buttonPressEvent(e);
    }

    void buttonReleaseEvent(XButtonEvent &e) override {
        if (e.button == Button4 || e.button == Button5)
            return;
        if (e.button == Button1 && m_grab != -1) {
            m_grab = -1;
            return;
        }
        FbMenu::buttonReleaseEvent(e);
    }

    void motionNotifyEvent(XMotionEvent &e) override {
        if (m_grab == -1) {
            FbMenu::motionNotifyEvent(e);
            return;
        }
        const int travel = track() - thumb();
        if (m_grab >= 0 && travel > 0) {
            const int pos = std::max(0, std::min(travel, e.y - m_grab));
            scroll((pos * limit() + travel / 2) / travel);
        }
    }

    void keyPressEvent(XKeyEvent &e) override {
        if (limit()) {
            switch (XLookupKeysym(&e, 0)) {
            case XK_Up:        scroll(m_first - 1); return;
            case XK_Down:      scroll(m_first + 1); return;
            case XK_Page_Up:   scroll(m_first - m_rows); return;
            case XK_Page_Down: scroll(m_first + m_rows); return;
            case XK_Home:      scroll(0); return;
            case XK_End:       scroll(limit()); return;
            }
        }
        FbMenu::keyPressEvent(e);
    }

protected:
    void redrawFrame(FbTk::FbDrawable &dst) override {
        FbMenu::redrawFrame(dst);
        if (!limit() || track() < 12)
            return;
        FbTk::GContext gc(dst);
        const int x = int(dst.width()) - 10;
        const int y = thumbTop();
        const int len = thumb();
        Display *d = FbTk::App::instance()->display();
        gc.setForeground(m_dark);
        dst.fillRectangle(gc.gc(), x - 7, 0, 15, track());
        gc.setForeground(m_gold);
        dst.drawLine(gc.gc(), x, 0, x, track() - 1);
        XSetLineAttributes(d, gc.gc(), 10, LineSolid, CapRound, JoinRound);
        dst.drawLine(gc.gc(), x, y + 5, x, y + len - 5);
        XSetLineAttributes(d, gc.gc(), 1, LineSolid, CapButt, JoinMiter);
        gc.setForeground(m_dark);
        for (int dy = -3; dy <= 3; dy += 3)
            dst.drawLine(gc.gc(), x - 3, y + len / 2 + dy, x + 3, y + len / 2 + dy);
    }

private:
    void wrap(int space, int ih) {
        const int padding = 2 * (ih + int(theme()->bevelWidth())) + 18;
        const int available = std::max(1, space - padding);
        const auto measure = [this](const std::string &s) {
            return int(theme()->frameFont().textWidth(FbTk::BiDiString(s)));
        };
        m_lines.clear();
        int widest = 0;
        for (const auto &text : m_source) {
            std::string line = text;
            while (measure(line) > available) {
                size_t split = line.rfind(' ');
                while (split != std::string::npos && split > 0 && measure(line.substr(0, split)) > available)
                    split = line.rfind(' ', split - 1);
                if (split == std::string::npos || split == 0) {
                    // A long command may have no spaces. Keep UTF-8 characters intact.
                    split = line.size();
                    do {
                        --split;
                        while (split && (line[split] & 0xc0) == 0x80)
                            --split;
                    } while (split && measure(line.substr(0, split)) > available);
                    if (!split)
                        break;
                }
                m_lines.push_back(line.substr(0, split));
                widest = available;
                line.erase(0, line.find_first_not_of(' ', split));
            }
            widest = std::max(widest, measure(line));
            m_lines.push_back(line);
        }
        m_width = std::min(space, widest + padding);
    }

    int limit() const { return std::max(0, int(m_lines.size()) - m_rows); }
    int track() const { return m_rows * int(theme()->itemHeight()); }
    int thumb() const {
        return std::min(track(), std::max(20, track() * m_rows / std::max(1, int(m_lines.size()))));
    }
    int thumbTop() const {
        return ((track() - thumb()) * m_first + limit() / 2) / std::max(1, limit());
    }
    void setLabels() {
        for (int i = 0; i < m_rows; ++i)
            find(i)->setLabel(FbTk::BiDiString(m_lines[m_first + i]));
    }
    void scroll(int first) {
        first = std::max(0, std::min(first, limit()));
        if (first == m_first)
            return;
        m_first = first;
        setLabels();
        frameWindow().updateBackground(false);
        frameWindow().clear();
        for (int i = m_rows; i < int(numberOfItems()); ++i)
            clearItem(i, false);
    }

    BScreen &m_screen;
    FbTk::Color m_gold, m_dark;
    std::vector<std::string> m_source, m_lines;
    unsigned int m_width = 1;
    int m_head = -1, m_rows = 0, m_first = 0, m_grab = -1;
};

ValanSigil::ValanSigil(const FbTk::FbWindow &parent, BScreen &screen)

    : ToolbarItem(ToolbarItem::SQUARE),

      m_screen(screen),

      m_window(parent, 0, 0, 96, 96,
               ExposureMask | EnterWindowMask | LeaveWindowMask |
                   ButtonPressMask | ButtonReleaseMask),

      m_display(FbTk::App::instance()->display()), m_gc(nullptr),
      m_visible(false) {

    m_gc = XCreateGC(m_display, m_window.window(), 0, nullptr);

    XSetGraphicsExposures(m_display, m_gc, False);

    FbTk::EventManager::instance()->add(*this, m_window.window());
}

ValanSigil::~ValanSigil() {

    hideHelp();
    m_screen.hideTooltip(m_window.window());

    FbTk::EventManager::instance()->remove(m_window.window());

    if (m_gc)
        XFreeGC(m_display, m_gc);
}

void ValanSigil::move(int x, int y) {

    m_window.move(x, y);
    redraw();
}

void ValanSigil::resize(unsigned int w, unsigned int h) {

    m_window.resize(w, h);
    redraw();
}

void ValanSigil::moveResize(int x, int y, unsigned int w, unsigned int h) {

    m_window.moveResize(x, y, w, h);
    redraw();
}

void ValanSigil::show() {

    m_visible = true;
    redraw();
    m_window.show();
    present();
}

void ValanSigil::hide() {

    m_help_pressed = false;
    hideHelp();
    m_screen.hideTooltip(m_window.window());

    m_visible = false;
    m_window.hide();
}

unsigned int ValanSigil::width() const {
    return m_window.width();
}

unsigned int ValanSigil::height() const {
    return m_window.height();
}

unsigned int ValanSigil::borderWidth() const {
    return m_window.borderWidth();
}

void ValanSigil::renderTheme(int alpha) {

    (void)alpha;

    if (m_help_theme)
        m_help_theme->reconfigTheme();

    if (m_help_menu)
        m_help_menu->reconfigure();
    if (m_shortcut_help)
        m_shortcut_help->reconfigure();
    if (m_terminal_help)
        m_terminal_help->reconfigure();

    redraw();
}

void ValanSigil::parentMoved() {
    redraw();
}

void ValanSigil::updateSizing() {
}

void ValanSigil::exposeEvent(XExposeEvent &event) {

    if (event.count == 0)
        present();
}

void ValanSigil::enterNotifyEvent(XCrossingEvent &event) {

    (void)event;
    _FB_USES_NLS;

    m_screen.showTooltip(m_window.window(),
        FbTk::BiDiString(_FB_XTEXT(ValanHelp, Tooltip, "Click for help",
                                 "Tooltip on the ValanSigil")));
}

void ValanSigil::leaveNotifyEvent(XCrossingEvent &event) {

    (void)event;

    m_screen.hideTooltip(m_window.window());
}

void ValanSigil::buttonPressEvent(XButtonEvent &event) {

    m_screen.hideTooltip(m_window.window());
    m_help_pressed = event.button == Button1;
}

void ValanSigil::buttonReleaseEvent(XButtonEvent &event) {
    if (event.button != Button1 || !m_help_pressed)
        return;

    m_help_pressed = false;

    // The toolbar closes open menus while handling the button press.
    if (event.x >= 0 && static_cast<unsigned int>(event.x) < width() &&
        event.y >= 0 && static_cast<unsigned int>(event.y) < height())
        showHelp(event.x_root, event.y_root);
}

void ValanSigil::showHelp(int x, int y) {
    m_help_x = x;
    m_help_y = y;
    if (!m_help_menu) {
        _FB_USES_NLS;
        m_help_theme.reset(new FbTk::MenuTheme(
            m_screen.screenNumber(),
            "valan.help",
            "Valan.Help"));

        m_help_menu.reset(new ValanHelpMenu(m_screen, *m_help_theme));
        m_help_menu->setLabel(
            _FB_XTEXT(ValanHelp, Title, "ValanWM Quick Help",
                      "Quick help menu title"));

        const FbTk::FbString lines[] = {
            _FB_XTEXT(ValanHelp, Programs,
                "Right-click the desktop and choose Applications.", "Open the application menu"),
            _FB_XTEXT(ValanHelp, Launcher,
                "Alt+F2 opens Run. Alt+F1 opens a terminal.", "Run and terminal shortcuts"),
            _FB_XTEXT(ValanHelp, Windows,
                "Alt+Tab switches windows. Alt+F4 closes the active window.", "Window shortcuts"),
            _FB_XTEXT(ValanHelp, WindowMenu,
                "Right-click a window tab to open its menu.", "Open the window menu"),
            _FB_XTEXT(ValanHelp, ToolbarMenu,
                "Right-click the toolbar for its menu.", "Toolbar help"),
            _FB_XTEXT(ValanHelp, Workspaces,
                "Click a triangle or press Ctrl+Alt+Left/Right to switch workspaces.",
                "Change workspace"),
            _FB_XTEXT(ValanHelp, Wheel,
                "Scroll over the triangles to switch workspaces.", "Toolbar help"),
            _FB_XTEXT(ValanHelp, Honeycomb,
                "Click a honeycomb cell to restore its window.", "Restore an iconified window"),
            _FB_XTEXT(ValanHelp, Calendar,
                "Click the date to open the calendar.", "Open the calendar"),
            _FB_XTEXT(ValanHelp, Audio,
                "Scroll to adjust volume. Left-click to mute or unmute.",
                "Adjust or mute audio"),
            _FB_XTEXT(ValanHelp, SoundCard,
                "Right-click the volume control to choose a sound card.", "Toolbar help"),
        };
        for (const auto &line : lines)
            m_help_menu->addLine(line);

        m_help_menu->insertItem(new FbTk::MenuSeparator);
        FbTk::RefCount<FbTk::Command<void>> shortcuts(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::showShortcutHelp));
        m_help_menu->insertCommand(_FB_XTEXT(ValanHelp, Shortcuts, "Default shortcuts",
                                             "Open the shortcut reference"), shortcuts);
        FbTk::RefCount<FbTk::Command<void>> terminal(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::showTerminalHelp));
        m_help_menu->insertCommand(_FB_XTEXT(ValanHelp, Terminal, "Terminal commands",
                                             "Open the terminal reference"), terminal);
        FbTk::RefCount<FbTk::Command<void>> close(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::hideHelp));
        m_help_menu->insertCommand(_FB_XTEXT(Windowmenu, Close, "Close", "Close the menu"), close);
    }

    m_help_menu->popup(x, y);
}

void ValanSigil::showShortcutHelp() {
    if (!m_help_theme)
        return;

    if (!m_shortcut_help) {
        _FB_USES_NLS;
        m_shortcut_help.reset(new ValanHelpMenu(m_screen, *m_help_theme));
        m_shortcut_help->setLabel(_FB_XTEXT(ValanHelp, Shortcuts, "Default shortcuts",
                                            "Shortcut reference title"));
        const auto line = [this](const FbTk::FbString &text) {
            m_shortcut_help->addLine(text);
        };
        line(_FB_XTEXT(ValanHelp, CloseOne, "Alt+F4    Close window", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, MinOne, "Alt+F9    Iconify window", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, LastOne, "Alt+Shift+F9    Restore last", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, Scope, "On the current workspace only", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, CloseAll, "Super+Alt+F4    Close all windows, including iconified ones", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, MinAll, "Super+Alt+F9    Iconify all windows", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, RestoreAll, "Super+Alt+Shift+F9    Restore all", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, Monitor, "On the monitor under the pointer", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, Side, "Super+Shift+H    Side by side", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, Stack, "Super+Shift+V    Stack vertically", "Shortcut"));
        line(_FB_XTEXT(ValanHelp, ExitHint,
            "Before exiting ValanWM, save your work on every workspace.", "Before exiting ValanWM"));
        m_shortcut_help->insertItem(new FbTk::MenuSeparator);
        FbTk::RefCount<FbTk::Command<void>> back(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::backToHelp));
        FbTk::RefCount<FbTk::Command<void>> close(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::hideHelp));
        m_shortcut_help->insertCommand(_FB_XTEXT(ValanHelp, Back, "Back to Quick Help",
                                                 "Return to the first page"), back);
        m_shortcut_help->insertCommand(_FB_XTEXT(Windowmenu, Close, "Close", "Close the menu"), close);
    }

    m_shortcut_help->popup(m_help_x, m_help_y);
}

void ValanSigil::showTerminalHelp() {
    if (!m_help_theme)
        return;

    if (!m_terminal_help) {
        _FB_USES_NLS;
        m_terminal_help.reset(new ValanHelpMenu(m_screen, *m_help_theme));
        m_terminal_help->setLabel(_FB_XTEXT(ValanHelp, Terminal, "Terminal commands",
                                            "Terminal reference title"));
        const auto line = [this](const FbTk::FbString &text) {
            m_terminal_help->addLine(text);
        };
        line(_FB_XTEXT(ValanHelp, Intro, "Alt+F1 opens a terminal. Type a command there.",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, Version, "valanwm -version    Show the version",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, Info, "valanwm -info    Show build information",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, Usage, "valanwm -help    List startup options",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, List, "valanwm -list-commands    List internal commands",
                       "Terminal reference"));
        m_terminal_help->addLine("");
        line(_FB_XTEXT(ValanHelp, Remote, "These commands require allowRemoteActions.",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, Reconfig, "valanwm-remote Reconfigure    Reload settings",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, Style, "valanwm-remote ReloadStyle    Reload the theme",
                       "Terminal reference"));
        line(_FB_XTEXT(ValanHelp, Restart, "valanwm-remote Restart    Restart ValanWM",
                       "Terminal reference"));
        m_terminal_help->insertItem(new FbTk::MenuSeparator);
        FbTk::RefCount<FbTk::Command<void>> back(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::backToHelp));
        FbTk::RefCount<FbTk::Command<void>> close(
            new FbTk::SimpleCommand<ValanSigil>(*this, &ValanSigil::hideHelp));
        m_terminal_help->insertCommand(_FB_XTEXT(ValanHelp, Back, "Back to Quick Help",
                                                 "Return to the first page"), back);
        m_terminal_help->insertCommand(_FB_XTEXT(Windowmenu, Close, "Close", "Close the menu"), close);
    }

    m_terminal_help->popup(m_help_x, m_help_y);
}

void ValanSigil::backToHelp() {
    showHelp(m_help_x, m_help_y);
}

void ValanSigil::hideHelp() {
    if (m_shortcut_help) m_shortcut_help->hide(true);
    if (m_terminal_help)
        m_terminal_help->hide(true);
    if (m_help_menu)
        m_help_menu->hide(true);
}

void ValanSigil::present() {

    if (!m_visible || !m_gc || m_buffer.drawable() == None)
        return;

    if (m_buffer.width() != width() || m_buffer.height() != height())
        return;

    XCopyArea(m_display, m_buffer.drawable(), m_window.window(), m_gc, 0, 0,
              width(), height(), 0, 0);
}

void ValanSigil::redraw() {

    if (!m_visible || !m_gc)
        return;

    const unsigned int w = width();
    const unsigned int h = height();

    if (w < 16 || h < 16)
        return;

    if (m_buffer.drawable() == None || m_buffer.width() != w ||
        m_buffer.height() != h) {

        m_buffer = None;

        m_buffer =
            XCreatePixmap(m_display, m_window.window(), w, h, m_window.depth());
    }

    if (m_buffer.drawable() == None)
        return;

    const int screen_num = m_window.screenNumber();

    const FbTk::Color face("#10151B", screen_num);

    // Fallback background.
    XSetForeground(m_display, m_gc, face.pixel());

    XFillRectangle(m_display, m_buffer.drawable(), m_gc, 0, 0, w, h);

    // Reuse the toolbar background.
    const FbTk::FbWindow *parent = m_window.parent();

    if (parent) {

        const Pixmap background = parent->renderedBackgroundPixmap();

        const int x = m_window.x() + m_window.borderWidth();

        const int y = m_window.y() + m_window.borderWidth();

        if (background != None && background != ParentRelative &&
            parent->depth() == m_window.depth() && x >= 0 && y >= 0 &&
            static_cast<unsigned int>(x) + w <= parent->width() &&
            static_cast<unsigned int>(y) + h <= parent->height()) {

            XCopyArea(m_display, background, m_buffer.drawable(), m_gc, x, y, w,
                      h, 0, 0);
        }
    }

    renderSigil();
    present();
}

void ValanSigil::renderSigil() {

    const int w = width();
    const int h = height();

    if (w < 16 || h < 16 || m_buffer.drawable() == None)
        return;

    const int screen_num = m_window.screenNumber();

    Visual *visual = DefaultVisual(m_display, screen_num);

    if (visual->c_class != TrueColor ||
        m_buffer.depth() !=
            static_cast<unsigned int>(DefaultDepth(m_display, screen_num)))
        return;

    XImage *image = XGetImage(m_display, m_buffer.drawable(), 0, 0, w, h,
                              AllPlanes, ZPixmap);

    if (!image)
        return;

    const unsigned long masks[3] = {visual->red_mask, visual->green_mask,
                                    visual->blue_mask};

    unsigned int shifts[3] = {0, 0, 0};

    for (int c = 0; c < 3; ++c) {

        if (masks[c] == 0) {
            XDestroyImage(image);
            return;
        }

        while (((masks[c] >> shifts[c]) & 1UL) == 0)
            ++shifts[c];
    }

    struct RGB {
        double r, g, b;
    };

    auto mix = [](RGB a, RGB b, double t) {
        t = std::max(0.0, std::min(1.0, t));

        return RGB{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                   a.b + (b.b - a.b) * t};
    };

    const RGB highlight = {244, 221, 160};
    const RGB brass = {176, 141, 87};
    const RGB shadow = {96, 69, 31};
    const RGB face = {16, 21, 27};

    const RGB blueLight = {164, 217, 255};
    const RGB blue = {50, 105, 173};
    const RGB blueDark = {9, 28, 56};

    const double cx = w / 2.0;
    const double cy = h / 2.0;

    const double radius = std::min(w, h) / 2.0 - 6.0;

    const double sqrt3 = 1.7320508075688772;

    // Distance from the center of a hexagon.
    auto hexDistance = [&](double x, double y) {
        x = std::abs(x);
        y = std::abs(y);

        return std::max(x * 2.0 / sqrt3, y + x / sqrt3);
    };

    // Distance to a line segment.
    auto segmentDistance = [](double x, double y, double ax, double ay,
                              double bx, double by) {
        const double dx = bx - ax;
        const double dy = by - ay;

        double t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy);

        t = std::max(0.0, std::min(1.0, t));

        const double px = x - (ax + t * dx);
        const double py = y - (ay + t * dy);

        return std::sqrt(px * px + py * py);
    };

    // Polished metallic surface.
    auto metal = [&](double t) {
        t = std::max(0.0, std::min(1.0, t));

        if (t < 0.5)
            return mix(shadow, brass, t * 2.0);

        return mix(brass, highlight, (t - 0.5) * 2.0);
    };

    const int samples = 4;
    const int total = samples * samples;

    for (int y = 0; y < h; ++y) {

        for (int x = 0; x < w; ++x) {

            const unsigned long original = XGetPixel(image, x, y);

            double bg[3];

            for (int c = 0; c < 3; ++c) {

                const unsigned long maximum = masks[c] >> shifts[c];

                bg[c] = 255.0 * ((original & masks[c]) >> shifts[c]) / maximum;
            }

            const RGB background = {bg[0], bg[1], bg[2]};

            RGB sum = {0, 0, 0};

            for (int sy = 0; sy < samples; ++sy) {

                for (int sx = 0; sx < samples; ++sx) {

                    const double px = (x + (sx + 0.5) / samples - cx) / radius;

                    const double py = (y + (sy + 0.5) / samples - cy) / radius;

                    const double d = hexDistance(px, py);

                    RGB color = background;

                    if (d <= 1.0) {

                        const double light = 0.5 - (px + py) * 0.35;

                        // Hexagonal metallic frame.
                        if (d > 0.96) {

                            color = metal(light);

                        } else if (d > 0.89) {

                            color = brass;

                        } else if (d > 0.85) {

                            color = metal(1.0 - light);

                        } else {

                            color = face;

                            // The golden V.
                            const double v1 = segmentDistance(
                                px, py, -0.53, -0.38, -0.20, 0.53);

                            const double v2 = segmentDistance(
                                px, py, -0.20, 0.53, 0.13, -0.38);

                            const double vd = std::min(v1, v2);

                            if (vd < 0.065) {

                                color = metal(1.0 - vd / 0.065);
                            }

                            // Valan's staff.
                            const double sd = segmentDistance(
                                px, py, 0.16, 0.53, 0.46, -0.30);

                            if (sd < 0.045) {

                                color = metal(1.0 - sd / 0.045);
                            }

                            // Small house on the staff.
                            const double hx = px - 0.46;
                            const double hy = py + 0.38;

                            const bool house = std::abs(hx) <= 0.115 &&
                                               hy >= -0.015 && hy <= 0.15;

                            const bool roof =
                                hy >= -0.16 && hy <= -0.015 &&
                                std::abs(hx) <= (hy + 0.16) * 1.05;

                            if (house || roof) {

                                color = metal(0.65 - hx * 2.0);
                            }

                            // Cobalt-blue window.
                            if (std::abs(hx) < 0.070 && hy > 0.025 &&
                                hy < 0.115) {

                                color =
                                    mix(blue, blueDark, (hy - 0.025) / 0.09);

                                if (hx < -0.025 && hy < 0.055) {

                                    color = mix(color, blueLight, 0.7);
                                }
                            }
                        }
                    }

                    sum.r += color.r;
                    sum.g += color.g;
                    sum.b += color.b;
                }
            }

            const double values[3] = {sum.r / total, sum.g / total,
                                      sum.b / total};

            unsigned long pixel = original;

            for (int c = 0; c < 3; ++c) {

                const unsigned long maximum = masks[c] >> shifts[c];

                const unsigned long value = static_cast<unsigned long>(
                    values[c] * maximum / 255.0 + 0.5);

                pixel &= ~masks[c];

                pixel |= (value << shifts[c]) & masks[c];
            }

            XPutPixel(image, x, y, pixel);
        }
    }

    XPutImage(m_display, m_buffer.drawable(), m_gc, image, 0, 0, 0, 0, w, h);

    XDestroyImage(image);
}
