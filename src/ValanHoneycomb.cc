#include "ValanHoneycomb.hh"

#include "Screen.hh"
#include "Window.hh"
#include "Layer.hh"
#include "fluxbox.hh"

#include "FbTk/EventManager.hh"
#include "FbTk/MemFun.hh"

#include <X11/extensions/shape.h>
#include <X11/Xlib.h>

#include <algorithm>

namespace {

const unsigned int HEX_WIDTH = 48;
const unsigned int HEX_HEIGHT = 56;
const int HEX_MARGIN = 12;
const char GOLD_COLOR[] = "#D4AF37";

const unsigned int ICON_SIZE = 32;
const unsigned int CELL_COUNT = 12;
const unsigned int CELLS_PER_ROW = 4;

// Skrivbordsindikatorer.
const unsigned int TRI_WIDTH = 58;
const unsigned int TRI_HEIGHT = 50;
const unsigned int TRI_STEP = 29;
const unsigned int TRI_COUNT = 4;

const char *const TRI_COLORS[TRI_COUNT] = {"#D4AF37", "#375CD4", "#37D461",
                                           "#D437AA"};

int cellX(unsigned int index) {
    const int row = index / CELLS_PER_ROW;
    const int col = index % CELLS_PER_ROW;

    return HEX_MARGIN + col * HEX_WIDTH + (row % 2) * (HEX_WIDTH / 2);
}

int cellY(BScreen &screen, unsigned int index) {
    const int row = index / CELLS_PER_ROW;

    return static_cast<int>(screen.rootWindow().height()) - HEX_MARGIN -
           HEX_HEIGHT - row * 42;
}

int triangleX(unsigned int index) {
    return HEX_MARGIN + 4 * HEX_WIDTH + HEX_WIDTH / 2 - TRI_WIDTH / 2 - 1 +
           index * TRI_STEP;
}

int triangleY(BScreen &screen) {
    return static_cast<int>(screen.rootWindow().height()) - HEX_MARGIN -
           TRI_HEIGHT;
}

} // namespace

bool ValanIconHover::over(Window owner, int index) const {
    return m_owner == owner && m_index == index &&
           m_screen.tooltipWindow().ownsTooltip(owner);
}

void ValanIconHover::clear() {
    if (m_owner == None)
        return;
    m_signals.leaveAll();
    m_screen.hideTooltip(m_owner);
    m_owner = None;
    m_index = -1;
}

void ValanIconHover::titleChanged(const std::string &, Focusable &icon) {
    if (icon.title().logical().empty())
        clear();
    else
        m_screen.updateTooltip(m_owner, icon.title());
}

void ValanIconHover::show(Window owner, int index, FluxboxWindow &icon,
                          const FbTk::FbWindow &anchor, bool vertical) {
    if (icon.title().logical().empty()) {
        clear();
        return;
    }

    // Keep an already visible tooltip mapped between adjacent cells.
    m_signals.leaveAll();
    m_owner = owner;
    m_index = index;
    m_screen.showTooltip(owner, icon.title(), &anchor, vertical);
    if (!m_screen.tooltipWindow().ownsTooltip(owner)) {
        m_owner = None;
        return;
    }
    m_signals.join(icon.titleSig(), FbTk::MemFun(*this, &ValanIconHover::titleChanged));
    m_signals.join(icon.dieSig(), FbTk::MemFunIgnoreArgs(*this, &ValanIconHover::clear));
}

ValanHoneycomb::Cell::Cell(BScreen &screen, unsigned int index)
    : hex_window(screen.rootWindow(), cellX(index), cellY(screen, index),
                 HEX_WIDTH, HEX_HEIGHT, ButtonPressMask | EnterWindowMask | LeaveWindowMask),
      icon_window(hex_window, 8, 12, ICON_SIZE, ICON_SIZE, ButtonPressMask),
      layeritem(hex_window,
                *screen.layerManager().getLayer(ResourceLayer::DESKTOP)),
      window(nullptr) {
    gold.setFromString(GOLD_COLOR, screen.screenNumber());
    // Bikakecellen tillhör ValanWM:s eget gränssnitt.
    // Den ska inte hanteras som ett programfönster.
    XSetWindowAttributes attributes;

    attributes.override_redirect = True;

    XChangeWindowAttributes(Fluxbox::instance()->display(), hex_window.window(),
                            CWOverrideRedirect, &attributes);
}

ValanHoneycomb::WorkspaceTriangle::WorkspaceTriangle(BScreen &screen,
                                                     unsigned int index)
    : triangle_window(screen.rootWindow(), triangleX(index), triangleY(screen),
                      TRI_WIDTH, TRI_HEIGHT, ButtonPressMask, true),

      input_window(screen.rootWindow(), triangleX(index), triangleY(screen),
                   TRI_WIDTH, TRI_HEIGHT, ButtonPressMask, true, false, 0,
                   InputOnly),

      layeritem(triangle_window,
                *screen.layerManager().getLayer(ResourceLayer::DESKTOP)) {

    color.setFromString(TRI_COLORS[index], screen.screenNumber());

    triangle_window.setBackgroundColor(color);

    layeritem.addWindow(input_window);
}

ValanHoneycomb::ValanHoneycomb(BScreen &screen) : m_screen(screen), m_hover(screen) {

    for (unsigned int i = 0; i < CELL_COUNT; ++i) {
        m_cells[i].reset(new Cell(screen, i));

        Cell &cell = *m_cells[i];

        shapeHexagon(cell, true);

        FbTk::EventManager::instance()->add(*this, cell.hex_window);

        FbTk::EventManager::instance()->add(*this, cell.icon_window);
    }
    for (unsigned int i = 0; i < TRI_COUNT; ++i) {

        m_triangles[i].reset(new WorkspaceTriangle(screen, i));

        FbTk::EventManager::instance()->add(*this,
                                            m_triangles[i]->triangle_window);

        FbTk::EventManager::instance()->add(*this,
                                            m_triangles[i]->input_window);
    }
    m_slots.join(m_screen.iconListSig(),
                 FbTk::MemFun(*this, &ValanHoneycomb::update));

    m_slots.join(m_screen.currentWorkspaceSig(),
                 FbTk::MemFun(*this, &ValanHoneycomb::update));

    m_slots.join(m_screen.workspaceAreaSig(),
                 FbTk::MemFun(*this, &ValanHoneycomb::update));

    update(m_screen);
}

ValanHoneycomb::~ValanHoneycomb() {
    for (auto &ptr : m_triangles) {

        if (!ptr)
            continue;

        FbTk::EventManager::instance()->remove(ptr->triangle_window);

        FbTk::EventManager::instance()->remove(ptr->input_window);

        ptr->input_window.hide();
        ptr->triangle_window.hide();
    }
    for (auto &ptr : m_cells) {
        Cell &cell = *ptr;

        FbTk::EventManager::instance()->remove(cell.icon_window);

        FbTk::EventManager::instance()->remove(cell.hex_window);

        cell.icon_window.hide();
        cell.hex_window.hide();
    }
}

void ValanHoneycomb::shapeHexagon(Cell &cell, bool empty) {

    Display *display = Fluxbox::instance()->display();

    Pixmap mask = XCreatePixmap(display, cell.hex_window.window(), HEX_WIDTH,
                                HEX_HEIGHT, 1);

    GC gc = XCreateGC(display, mask, 0, nullptr);

    XSetForeground(display, gc, 0);

    XFillRectangle(display, mask, gc, 0, 0, HEX_WIDTH, HEX_HEIGHT);

    XPoint outer[6] = {{24, 0}, {47, 14}, {47, 41}, {24, 55}, {0, 41}, {0, 14}};

    XPoint inner[6] = {{24, 3}, {45, 15}, {45, 40}, {24, 52}, {2, 40}, {2, 15}};

    XSetForeground(display, gc, 1);

    XFillPolygon(display, mask, gc, outer, 6, Convex, CoordModeOrigin);

    // Skär ut mitten av den tomma cellen.
    if (empty) {
        XSetForeground(display, gc, 0);

        XFillPolygon(display, mask, gc, inner, 6, Convex, CoordModeOrigin);
    }

    XShapeCombineMask(display, cell.hex_window.window(), ShapeBounding, 0, 0,
                      mask, ShapeSet);

    XFreeGC(display, gc);
    XFreePixmap(display, mask);
}

void ValanHoneycomb::paintHexagon(Cell &cell, bool empty) {

    Display *display = Fluxbox::instance()->display();

    const Window xid = cell.hex_window.window();

    XWindowAttributes attributes;
    XGetWindowAttributes(display, xid, &attributes);

    Pixmap background =
        XCreatePixmap(display, xid, HEX_WIDTH, HEX_HEIGHT, attributes.depth);

    GC gc = XCreateGC(display, background, 0, nullptr);

    // Guld utgör cellens ram.
    XSetForeground(display, gc, cell.gold.pixel());

    XFillRectangle(display, background, gc, 0, 0, HEX_WIDTH, HEX_HEIGHT);

    if (!empty) {

        XPoint inner[6] = {{24, 3},  {45, 15}, {45, 40},
                           {24, 52}, {2, 40},  {2, 15}};

        // Behåll fönstrets regnbågsfärg.
        XSetForeground(display, gc, cell.color.pixel());

        XFillPolygon(display, background, gc, inner, 6, Convex,
                     CoordModeOrigin);
    }

    XSetWindowBackgroundPixmap(display, xid, background);

    XClearWindow(display, xid);

    XFreeGC(display, gc);
    XFreePixmap(display, background);
}

void ValanHoneycomb::updateCell(Cell &cell, FluxboxWindow &window) {

    Display *display = Fluxbox::instance()->display();
    const int screen = m_screen.screenNumber();

    cell.window = &window;

    // Använd fönstrets befintliga regnbågsfärg.
    cell.color.setFromString(window.frame().valanColorName(), screen);

    shapeHexagon(cell, false);
    paintHexagon(cell, false);

    const FbTk::PixmapWithMask &source = window.icon();

    // Saknas programikon visas endast färgen.
    if (source.pixmap().drawable() == None || source.width() == 0 ||
        source.height() == 0) {

        cell.icon_window.hide();
        cell.icon_window.invalidateBackground();
        cell.icon.pixmap() = 0;
        cell.icon.mask() = 0;

        cell.hex_window.show();
        return;
    }

    // Kopiera originalikonen.
    cell.icon_window.hide();
    cell.icon_window.invalidateBackground();

    cell.icon.pixmap().copy(source.pixmap().drawable(),
                            DefaultDepth(display, screen), screen);

    if (source.mask().drawable() != None) {
        cell.icon.mask().copy(source.mask().drawable(), 0, 0);
    } else {
        cell.icon.mask() = 0;
    }

    // Behåll ikonens proportioner.
    unsigned int w = source.width();
    unsigned int h = source.height();

    if (w >= h) {
        h = std::max(1u, h * ICON_SIZE / w);
        w = ICON_SIZE;
    } else {
        w = std::max(1u, w * ICON_SIZE / h);
        h = ICON_SIZE;
    }

    cell.icon.scale(w, h);

    // Centrera programikonen.
    cell.icon_window.moveResize((HEX_WIDTH - w) / 2, (HEX_HEIGHT - h) / 2, w,
                                h);

    cell.icon_window.setBackgroundPixmap(cell.icon.pixmap().drawable());

    XShapeCombineMask(display, cell.icon_window.window(), ShapeBounding, 0, 0,
                      cell.icon.mask().drawable(), ShapeSet);

    cell.icon_window.clear();
    cell.icon_window.show();
    cell.hex_window.show();
}

void ValanHoneycomb::hideCell(Cell &cell) {
    cell.window = nullptr;

    cell.icon_window.hide();

    cell.icon_window.invalidateBackground();
    cell.icon.pixmap() = 0;
    cell.icon.mask() = 0;

    // Visa den tomma gyllene cellen.
    shapeHexagon(cell, true);
    paintHexagon(cell, true);

    cell.hex_window.show();
}

void ValanHoneycomb::shapeTriangle(WorkspaceTriangle &triangle,
                                   unsigned int index, bool active) {

    Display *display = Fluxbox::instance()->display();

    const Window xid = triangle.triangle_window.window();

    Pixmap mask = XCreatePixmap(display, xid, TRI_WIDTH, TRI_HEIGHT, 1);

    GC gc = XCreateGC(display, mask, 0, nullptr);

    XSetForeground(display, gc, 0);

    XFillRectangle(display, mask, gc, 0, 0, TRI_WIDTH, TRI_HEIGHT);

    XPoint outer[3] = {{0, 49}, {29, 0}, {57, 49}};

    XPoint inner[3] = {{4, 47}, {29, 5}, {53, 47}};

    // Varannan triangel pekar nedåt.
    if (index % 2 != 0) {

        for (int i = 0; i < 3; ++i) {
            outer[i].y = 49 - outer[i].y;
            inner[i].y = 49 - inner[i].y;
        }
    }

    XSetForeground(display, gc, 1);

    XFillPolygon(display, mask, gc, outer, 3, Convex, CoordModeOrigin);
    // Keep the entire triangle clickable.
    if (triangle.input_window != None) {
        XShapeCombineMask(display, triangle.input_window.window(), ShapeInput,
                          0, 0, mask, ShapeSet);
    }

    // Inaktiva skrivbord får transparent mitt.
    if (!active) {

        XSetForeground(display, gc, 0);

        XFillPolygon(display, mask, gc, inner, 3, Convex, CoordModeOrigin);
    }

    XShapeCombineMask(display, xid, ShapeBounding, 0, 0, mask, ShapeSet);

    XFreeGC(display, gc);
    XFreePixmap(display, mask);

    triangle.triangle_window.clear();
}

void ValanHoneycomb::setTrianglesInToolbar(bool enabled) {
    if (m_triangles_in_toolbar == enabled)
        return;
    m_triangles_in_toolbar = enabled;
    if (enabled) {
        for (auto &triangle : m_triangles) {
            triangle->input_window.hide();
            triangle->triangle_window.hide();
        }
    } else {
        updateTriangles();
    }
}

void ValanHoneycomb::updateTriangles() {
    if (m_triangles_in_toolbar)
        return;

    const unsigned int active = m_screen.currentWorkspaceID();

    const size_t count = m_screen.numberOfWorkspaces();

    for (unsigned int i = 0; i < TRI_COUNT; ++i) {

        WorkspaceTriangle &triangle = *m_triangles[i];

        if (i >= count) {
            triangle.input_window.hide();
            triangle.triangle_window.hide();
            continue;
        }

        const int x = triangleX(i);
        const int y = triangleY(m_screen);

        triangle.triangle_window.move(x, y);
        triangle.input_window.move(x, y);

        shapeTriangle(triangle, i, i == active);

        triangle.triangle_window.show();
        triangle.input_window.show();
    }
}

void ValanHoneycomb::setCellsInToolbar(bool enabled) {
    if (m_cells_in_toolbar == enabled)
        return;
    m_hover.clear();
    m_cells_in_toolbar = enabled;
    if (enabled) {
        for (auto &cell : m_cells) {
            cell->window = nullptr;
            cell->icon_window.hide();
            cell->hex_window.hide();
        }
    } else {
        update(m_screen);
    }
}

std::array<FluxboxWindow *, 12> ValanHoneycomb::visibleIcons(BScreen &screen) {
    std::array<FluxboxWindow *, 12> icons{};
    unsigned int index = 0;
    for (auto *window : screen.iconList()) {
        if (!window || (!window->isStuck() &&
                        window->workspaceNumber() != screen.currentWorkspaceID()))
            continue;
        icons[index++] = window;
        if (index == icons.size())
            break;
    }
    return icons;
}

void ValanHoneycomb::update(BScreen &screen) {
    m_hover.clear();
    updateTriangles();
    if (m_cells_in_toolbar)
        return;

    const auto icons = visibleIcons(screen);
    for (unsigned int i = 0; i < CELL_COUNT; ++i) {
        Cell &cell = *m_cells[i];
        cell.hex_window.move(cellX(i), cellY(screen, i));
        if (icons[i])
            updateCell(cell, *icons[i]);
        else
            hideCell(cell);
    }
}

void ValanHoneycomb::enterNotifyEvent(XCrossingEvent &event) {
    if (m_cells_in_toolbar || event.detail == NotifyInferior || event.mode != NotifyNormal)
        return;
    for (unsigned int i = 0; i < CELL_COUNT; ++i) {
        Cell &cell = *m_cells[i];
        if (event.window != cell.hex_window.window())
            continue;
        if (cell.window)
            m_hover.show(event.window, i, *cell.window, cell.hex_window, false);
        else
            m_hover.clear();
        return;
    }
}

void ValanHoneycomb::leaveNotifyEvent(XCrossingEvent &event) {
    if (event.detail != NotifyInferior)
        m_hover.clear();
}

void ValanHoneycomb::buttonPressEvent(XButtonEvent &event) {
    m_hover.clear();

    // Workspace triangles.
    for (unsigned int i = 0; i < TRI_COUNT; ++i) {

        if (event.window == m_triangles[i]->triangle_window.window() ||
            event.window == m_triangles[i]->input_window.window()) {

            switch (event.button) {

            case Button1:
                if (i < m_screen.numberOfWorkspaces())
                    m_screen.changeWorkspaceID(i);
                break;

            case Button4:
                m_screen.prevWorkspace();
                break;

            case Button5:
                m_screen.nextWorkspace();
                break;

            default:
                break;
            }

            return;
        }
    }

    // Honeycomb cells respond only to left clicks.
    if (event.button != Button1)
        return;

    for (auto &ptr : m_cells) {

        Cell &cell = *ptr;

        if (event.window == cell.hex_window.window() ||
            event.window == cell.icon_window.window()) {

            FluxboxWindow *window = cell.window;

            if (window)
                window->deiconify(true);

            return;
        }
    }
}