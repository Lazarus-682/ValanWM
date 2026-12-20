#ifndef VALANSIGIL_HH
#define VALANSIGIL_HH

#include "ToolbarItem.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/FbPixmap.hh"
#include "FbTk/EventHandler.hh"

#include <memory>

class BScreen;
class ValanHelpMenu;

namespace FbTk {
    class MenuTheme;
}

class ValanSigil : public ToolbarItem, public FbTk::EventHandler {
  public:
    unsigned int preferredThickness() const override {
        return 96;
    }
    ValanSigil(const FbTk::FbWindow &parent, BScreen &screen);

    ~ValanSigil() override;

    void move(int x, int y) override;

    void resize(unsigned int w, unsigned int h) override;

    void moveResize(int x, int y, unsigned int w, unsigned int h) override;

    void show() override;
    void hide() override;

    unsigned int width() const override;
    unsigned int height() const override;
    unsigned int borderWidth() const override;

    void renderTheme(int alpha) override;
    void parentMoved() override;
    void updateSizing() override;

    void exposeEvent(XExposeEvent &event) override;

    void enterNotifyEvent(XCrossingEvent &event) override;

    void leaveNotifyEvent(XCrossingEvent &event) override;

    void buttonPressEvent(XButtonEvent &event) override;
    void buttonReleaseEvent(XButtonEvent &event) override;

  private:
    void redraw();
    void renderSigil();
    void present();
    void showHelp(int x, int y);
    void showTerminalHelp();
    void showShortcutHelp();
    void backToHelp();
    void hideHelp();

    BScreen &m_screen;

    FbTk::FbWindow m_window;
    FbTk::FbPixmap m_buffer;

    Display *m_display;
    GC m_gc;

    bool m_visible;
    bool m_help_pressed = false;
    std::unique_ptr<FbTk::MenuTheme> m_help_theme;
    std::unique_ptr<ValanHelpMenu> m_help_menu;
    std::unique_ptr<ValanHelpMenu> m_terminal_help;
    std::unique_ptr<ValanHelpMenu> m_shortcut_help;
    int m_help_x = 0;
    int m_help_y = 0;
};

#endif // VALANSIGIL_HH
