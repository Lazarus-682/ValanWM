#ifndef VALANHONEYCOMB_HH
#define VALANHONEYCOMB_HH

#include "FbTk/EventHandler.hh"
#include "FbTk/FbWindow.hh"
#include "FbTk/LayerItem.hh"
#include "FbTk/Signal.hh"
#include "FbTk/Color.hh"
#include "FbTk/PixmapWithMask.hh"

#include <array>
#include <memory>
#include <string>

class BScreen;
class FluxboxWindow;
class Focusable;

// One hover state per event receiver. Never retain a client across events.
class ValanIconHover {
public:
    explicit ValanIconHover(BScreen &screen): m_screen(screen) { }
    ~ValanIconHover() { clear(); }
    void clear();
    bool over(Window owner, int index) const;
    void show(Window owner, int index, FluxboxWindow &icon,
              const FbTk::FbWindow &anchor, bool vertical);
private:
    void titleChanged(const std::string &, Focusable &icon);
    BScreen &m_screen;
    Window m_owner = None;
    int m_index = -1;
    FbTk::SignalTracker m_signals;
};

class ValanHoneycomb : public FbTk::EventHandler {
  public:
    explicit ValanHoneycomb(BScreen &screen);
    ~ValanHoneycomb();

    void update(BScreen &screen);
    void setTrianglesInToolbar(bool enabled);
    void setCellsInToolbar(bool enabled);
    static std::array<FluxboxWindow *, 12> visibleIcons(BScreen &screen);
    void enterNotifyEvent(XCrossingEvent &event) override;
    void leaveNotifyEvent(XCrossingEvent &event) override;
    void buttonPressEvent(XButtonEvent &event) override;

  private:
    struct Cell {
        FbTk::Color color;
        FbTk::Color gold;
        FbTk::PixmapWithMask icon;
        FbTk::FbWindow hex_window;
        FbTk::FbWindow icon_window;
        FbTk::LayerItem layeritem;

        FluxboxWindow *window;

        Cell(BScreen &screen, unsigned int index);
    };

    struct WorkspaceTriangle {
        FbTk::Color color;
        FbTk::FbWindow triangle_window;
        FbTk::FbWindow input_window;
        FbTk::LayerItem layeritem;

        WorkspaceTriangle(BScreen &screen, unsigned int index);
    };

    void shapeTriangle(WorkspaceTriangle &triangle, unsigned int index,
                       bool active);

    void updateTriangles();

    void shapeHexagon(Cell &cell, bool empty);
    void paintHexagon(Cell &cell, bool empty);
    void updateCell(Cell &cell, FluxboxWindow &window);
    void hideCell(Cell &cell);

    BScreen &m_screen;

    ValanIconHover m_hover;
    std::array<std::unique_ptr<Cell>, 12> m_cells;
    std::array<std::unique_ptr<WorkspaceTriangle>, 4> m_triangles;

    bool m_cells_in_toolbar = false;
    bool m_triangles_in_toolbar = false;
    FbTk::SignalTracker m_slots;
};

#endif