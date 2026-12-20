#include "ValanCalendar.hh"
#include "ValanHolidays.hh"
#include "ValanMoon.hh"
#include "Screen.hh"
#include "fluxbox.hh"

#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/GContext.hh"
#include "FbTk/KeyUtil.hh"
#include "FbTk/SimpleCommand.hh"
#include "FbTk/TextBox.hh"
#include "FbTk/TextButton.hh"

#include <X11/keysym.h>

#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <sstream>

namespace {

const int CAL_WIDTH = 320;
const int CAL_HEIGHT = 280;

const int CELL_WIDTH = 38;
const int CELL_HEIGHT = 30;

const int GRID_X = 8;
const int GRID_Y = 70;
const int WEEK_WIDTH = 48;

const char *months[] = {"Januari",   "Februari", "Mars",     "April",
                        "Maj",       "Juni",     "Juli",     "Augusti",
                        "September", "Oktober",  "November", "December"};

const char *days[] = {"V",       "Måndag", "Tisdag", "Onsdag",
                      "Torsdag", "Fredag", "Lördag", "Söndag"};

unsigned long getColor(Display *dpy, Colormap cmap, const char *name,
                       unsigned long fallback) {
    XColor color, exact;

    if (XAllocNamedColor(dpy, cmap, name, &color, &exact))
        return color.pixel;

    return fallback;
}

// ValanWM: five-pointed star for personal calendar notes.
void drawStar(Display *display, Window win, GC gc, int cx, int cy, int radius,
              unsigned long color) {

    if (radius < 2)
        return;

    constexpr double PI = 3.14159265358979323846;

    const double inner_radius = radius * 0.382;

    XPoint points[10];

    for (int i = 0; i < 10; ++i) {

        const double angle = -PI / 2.0 + i * PI / 5.0;

        const double r = (i % 2 == 0) ? radius : inner_radius;

        points[i].x = static_cast<short>(cx + std::lround(r * std::cos(angle)));

        points[i].y = static_cast<short>(cy + std::lround(r * std::sin(angle)));
    }

    XSetForeground(display, gc, color);

    XFillPolygon(display, win, gc, points, 10, Nonconvex, CoordModeOrigin);
}

void drawCentered(const FbTk::FbWindow &window, GC gc, const FbTk::Font &font,
                  int x, int y, const char *text) {

    const size_t len = std::strlen(text);
    const int width = font.textWidth(text, len);

    font.drawText(window, window.screenNumber(), gc, text, len, x - width / 2,
                  y);
}

// ValanWM: preferred line breaks in Swedish holidays.
std::string holidayBreaks(const std::string &text) {

    if (text == "Midsommarafton")
        return "Midsommar afton";

    if (text == "Midsommardagen")
        return "Midsommar dagen";

    if (text == "Valborgsmässoafton")
        return "Valborgs mässoafton";

    if (text == "Kristi himmelsfärdsdag")
        return "Kristi himmelsfärds dag";

    if (text == "Nationaldagen")
        return "National dagen";

    if (text == "Långfredagen")
        return "Lång fredagen";

    if (text == "Nyårsdagen")
        return "Nyårs dagen";

    if (text == "Nyårsafton")
        return "Nyårs afton";

    if (text == "Trettondedag jul")
        return "Trettonde dag jul";

    return text;
}

// ValanWM: centered text within a calendar cell.
int drawWrappedCentered(const FbTk::FbWindow &window, GC gc,
                        const FbTk::Font &font, int center_x, int baseline,
                        int max_width, int bottom, const std::string &text) {

    if (max_width <= 0 || text.empty())
        return baseline;

    int line_height = font.height() + 2;

    std::vector<std::string> lines;

    if (font.textWidth(text.c_str(), text.size()) <= max_width) {

        lines.push_back(text);

    } else {

        std::istringstream words(holidayBreaks(text));

        std::string word;
        std::string line;

        while (words >> word) {

            const std::string candidate =
                line.empty() ? word : line + " " + word;

            if (font.textWidth(candidate.c_str(), candidate.size()) <=
                max_width) {

                line = candidate;

            } else {

                if (!line.empty())
                    lines.push_back(line);

                line.clear();

                // Split long words at UTF-8 character boundaries.
                for (std::size_t pos = 0; pos < word.size();) {

                    std::size_t end = pos + 1;

                    while (end < word.size() &&
                           (static_cast<unsigned char>(word[end]) & 0xC0) ==
                               0x80) {
                        ++end;
                    }

                    const std::string character = word.substr(pos, end - pos);

                    const std::string part = line + character;

                    if (font.textWidth(part.c_str(), part.size()) > max_width) {

                        if (!line.empty())
                            lines.push_back(line);

                        line.clear();
                    }

                    if (font.textWidth(character.c_str(), character.size()) <=
                        max_width) {

                        line += character;
                    }

                    pos = end;
                }
            }
        }

        if (!line.empty())
            lines.push_back(line);
    }
    // Reduce line spacing when vertical space is limited.
    if (lines.size() > 1) {

        const int available =
            bottom - baseline - (font.height() - font.ascent());

        const int fitted_spacing =
            available / static_cast<int>(lines.size() - 1);

        line_height = std::max(static_cast<int>(font.height()),
                               std::min(line_height, fitted_spacing));
    }
    for (const auto &line : lines) {

        if (baseline + font.height() - font.ascent() > bottom)
            break;

        drawCentered(window, gc, font, center_x, baseline, line.c_str());

        baseline += line_height;
    }

    return baseline;
}

// ValanWM: draw the illuminated lunar surface.
void drawMoon(Display *display, Window win, GC gc, int cx, int cy, int radius,
              double phase, unsigned long light, unsigned long dark,
              unsigned long border) {

    const int diameter = radius * 2;

    constexpr double PI = 3.14159265358979323846;

    const double terminator = std::cos(2.0 * PI * phase);

    // Dark lunar disc.
    XSetForeground(display, gc, dark);

    XFillArc(display, win, gc, cx - radius, cy - radius, diameter, diameter, 0,
             360 * 64);

    // Illuminated lunar surface.
    XSetForeground(display, gc, light);

    for (int y = -radius + 1; y < radius; ++y) {

        const double half_width = std::sqrt(radius * radius - y * y);

        int left;
        int right;

        if (ValanMoon::waxing(phase)) {
            left = static_cast<int>(std::ceil(terminator * half_width));

            right = static_cast<int>(std::floor(half_width));
        } else {
            left = static_cast<int>(std::ceil(-half_width));

            right = static_cast<int>(std::floor(-terminator * half_width));
        }

        if (left <= right && ValanMoon::illumination(phase) > 0.0) {
            XDrawLine(display, win, gc, cx + left, cy + y, cx + right, cy + y);
        }
    }

    // Lunar outline.
    XSetForeground(display, gc, border);

    XDrawArc(display, win, gc, cx - radius, cy - radius, diameter, diameter, 0,
             360 * 64);
}

} // namespace

class ValanCalendar::NoteEditor : public FbTk::EventHandler {
  public:
    explicit NoteEditor(ValanCalendar &calendar)
        : m_calendar(calendar),
          m_window(calendar.m_window, 0, 0, 1, 1, ExposureMask),
          m_gc(m_window), m_entry(m_window, calendar.m_theme.noteFont(), ""),
          m_entry_gc(m_entry),
          m_save(m_window, calendar.m_theme.noteFont(),
                 FbTk::BiDiString("Spara")),
          m_remove(m_window, calendar.m_theme.noteFont(),
                   FbTk::BiDiString("Ta bort")),
          m_cancel(m_window, calendar.m_theme.noteFont(),
                   FbTk::BiDiString("Avbryt")) {
        m_window.setBorderWidth(1);
        m_entry.setBorderWidth(1);
        m_entry.setEventMask(m_entry.eventMask() | FocusChangeMask);
        m_entry.setGC(m_entry_gc.gc());
        m_entry.setPadding(4);

        using Command = FbTk::SimpleCommand<NoteEditor>;
        FbTk::RefCount<FbTk::Command<void>> save(
            new Command(*this, &NoteEditor::save));
        FbTk::RefCount<FbTk::Command<void>> remove(
            new Command(*this, &NoteEditor::remove));
        FbTk::RefCount<FbTk::Command<void>> cancel(
            new Command(*this, &NoteEditor::hide));
        m_save.setOnClick(save);
        m_remove.setOnClick(remove);
        m_cancel.setOnClick(cancel);

        auto *events = FbTk::EventManager::instance();
        events->add(*this, m_window);
        events->addParent(*this, m_window);
        m_window.showSubwindows();
    }

    void show(const std::tm &day) {
        m_day = day;
        char date[32];
        std::snprintf(date, sizeof(date), "%04d-%02d-%02d", day.tm_year + 1900,
                      day.tm_mon + 1, day.tm_mday);
        m_title = std::string("Anteckning ") + date;

        renderTheme();
        m_entry.setText(FbTk::BiDiString(m_calendar.m_notes.lookup(
            day.tm_year + 1900, day.tm_mon + 1, day.tm_mday)));
        m_entry.select(0, 0);

        m_visible = true;
        m_window.show();
        m_window.raise();
        Fluxbox::instance()->setShowingDialog(true);
        focus();
    }

    void hide() {
        if (!m_visible)
            return;

        m_visible = false;
        Display *display = m_calendar.m_display;
        Window focused;
        int revert;
        XGetInputFocus(display, &focused, &revert);
        if (focused == m_entry.window())
            XSetInputFocus(display, PointerRoot, RevertToPointerRoot, CurrentTime);

        m_window.hide();
        if (!Fluxbox::instance()->isShuttingDown())
            Fluxbox::instance()->setShowingDialog(false);
    }

    bool visible() const { return m_visible; }

    void focus() { m_entry.setInputFocus(); }

    void exposeEvent(XExposeEvent &event) override {
        if (event.window == m_window.window() && event.count == 0)
            redraw();
    }

    void keyPressEvent(XKeyEvent &event) override {
        if (!m_visible || event.window != m_entry.window() ||
            FbTk::KeyUtil::instance().isolateModifierMask(event.state))
            return;

        const KeySym key = XLookupKeysym(&event, 0);
        if (key == XK_Return || key == XK_KP_Enter)
            save();
        else if (key == XK_Escape)
            hide();
    }

    void renderTheme() {
        const auto &theme = m_calendar.m_theme;
        const int padding = 10;
        const int row_height = theme.noteFont().height() + 10;
        const int width =
            std::max(1, std::min(560, m_calendar.m_width - 2 * padding));
        const int height = 3 * row_height + 3 * padding;

        m_window.moveResize(std::max(0, (m_calendar.m_width - width) / 2),
                            std::max(0, (m_calendar.m_height - height) / 2),
                            width, height);
        m_window.setBackgroundColor(theme.backgroundColor());
        m_window.setBorderColor(theme.borderColor());

        m_gc.setForeground(theme.dayColor());
        m_entry_gc.setForeground(theme.todayTextColor());
        m_entry.setBackgroundColor(theme.todayBackgroundColor());
        m_entry.setBorderColor(theme.borderColor());
        m_entry.moveResize(padding, padding + row_height,
                           std::max(1, width - 2 * padding - 2), row_height - 2);
        m_entry.clear();

        const int button_width = std::max(1, (width - 4 * padding) / 3);
        int x = padding;
        for (auto *button : {&m_save, &m_remove, &m_cancel}) {
            button->setGC(m_gc.gc());
            button->setJustify(FbTk::CENTER);
            button->setBackgroundColor(theme.gridColor());
            button->setPressedColor(theme.backgroundColor());
            button->moveResize(x, 2 * (padding + row_height),
                               button_width, row_height);
            button->clear();
            x += button_width + padding;
        }

        redraw();
    }

  private:
    void redraw() {
        m_window.clear();
        const auto &font = m_calendar.m_theme.noteFont();
        drawCentered(m_window, m_gc.gc(), font, m_window.width() / 2,
                     10 + font.ascent(), m_title.c_str());
    }

    void save() { apply(m_entry.text()); }

    void remove() { apply(""); }

    void apply(const std::string &text) {
        if (!m_visible)
            return;

        if (!m_calendar.m_notes.setNote(m_calendar.m_notes_filename,
                                       m_day.tm_year + 1900, m_day.tm_mon + 1,
                                       m_day.tm_mday, text)) {
            m_title = text.find_first_of("\r\n") == std::string::npos
                ? "Kunde inte uppdatera anteckningen"
                : "Skriv anteckningen på en rad";
            redraw();
            focus();
            return;
        }

        m_calendar.redraw();
        hide();
    }

    ValanCalendar &m_calendar;
    FbTk::FbWindow m_window;
    FbTk::GContext m_gc;
    FbTk::TextBox m_entry;
    FbTk::GContext m_entry_gc;
    FbTk::TextButton m_save, m_remove, m_cancel;
    std::tm m_day{};
    std::string m_title;
    bool m_visible = false;
};

ValanCalendar::ValanCalendar(int screen)
    : m_window(screen, 0, 0, CAL_WIDTH, CAL_HEIGHT,
               ExposureMask | ButtonPressMask | PointerMotionMask |
                   LeaveWindowMask,
               true, true),
      m_display(FbTk::App::instance()->display()), m_gc(0), m_theme(screen),
      m_year(2026), m_month(0), m_width(CAL_WIDTH), m_height(CAL_HEIGHT),
      m_cell_width(CELL_WIDTH), m_cell_height(CELL_HEIGHT), m_week_rows(6),
      m_grid_x(GRID_X), m_grid_y(GRID_Y), m_visible(false),
      m_hovered_symbol(-1) {

    m_gc = XCreateGC(m_display, m_window.window(), 0, 0);

    XSetWindowBackground(m_display, m_window.window(),
                         m_theme.backgroundColor().pixel());

    FbTk::EventManager::instance()->add(*this, m_window.window());
}

ValanCalendar::~ValanCalendar() {
    hide();
    FbTk::EventManager::instance()->remove(m_window.window());

    if (m_gc)
        XFreeGC(m_display, m_gc);
}

void ValanCalendar::toggle(const FbTk::FbWindow &anchor) {

    if (m_visible) {
        hide();
        return;
    }

    const time_t now = time(0);
    struct tm *today = localtime(&now);

    if (!today)
        return;

    m_year = today->tm_year + 1900;
    m_month = today->tm_mon;
    // Load personal name days and calendar notes.
    const char *home = std::getenv("HOME");

    m_namedays = ValanNameDays();
    m_notes = ValanNotes();
    m_notes_filename.clear();

    if (home) {
        const std::string config_dir = std::string(home) + "/.valanwm/";

        m_namedays.load(config_dir + "namedays");
        m_notes_filename = config_dir + "notes";
        m_notes.load(m_notes_filename);
    }

    Window root = FbTk::FbWindow::rootWindow(m_display, anchor.window());

    XWindowAttributes attr;

    if (!XGetWindowAttributes(m_display, root, &attr))
        return;

    int sx = 0;
    int sy = 0;
    int sw = attr.width;
    int sh = attr.height;

    BScreen *screen = Fluxbox::instance()->searchScreen(root);

    if (screen) {

        const int head = screen->getHead(anchor);

        sx = screen->getHeadX(head);
        sy = screen->getHeadY(head);
        sw = screen->getHeadWidth(head);
        sh = screen->getHeadHeight(head);
    }

    // Use the entire monitor.
    m_width = std::max(1, sw);
    m_height = std::max(1, sh);

    // Dynamic calendar geometry.
    m_grid_x = 10;
    m_grid_y = 60;

    m_cell_width = std::max(1, (m_width - 2 * m_grid_x - 48) / 7);

    m_cell_height = std::max(1, (m_height - m_grid_y - 40) / 6);

    // Center on the selected monitor.
    const int x = sx + (sw - m_width) / 2;

    const int y = sy + (sh - m_height) / 2;

    m_window.moveResize(x, y, m_width, m_height);

    m_visible = true;

    m_window.show();
    m_window.raise();

    redraw();
}

void ValanCalendar::hide() {
    hideCalendarTooltip();
    m_visible = false;
    m_window.hide();

    if (m_note_editor)
        m_note_editor->hide();
}

void ValanCalendar::changeMonth(int delta) {
    hideCalendarTooltip();
    m_month += delta;

    if (m_month < 0) {
        m_month = 11;
        --m_year;
    }

    if (m_month > 11) {
        m_month = 0;
        ++m_year;
    }

    redraw();
}

void ValanCalendar::exposeEvent(XExposeEvent &event) {

    if (event.count == 0)
        redraw();
}

void ValanCalendar::buttonPressEvent(XButtonEvent &event) {
    if (!m_visible)
        return;

    if (m_note_editor && m_note_editor->visible()) {
        m_note_editor->focus();
        return;
    }
    hideCalendarTooltip();
    if (event.button == Button3) {
        hide();
        return;
    }

    if (event.button == Button4) {
        changeMonth(-1);
        return;
    }

    if (event.button == Button5) {
        changeMonth(1);
        return;
    }

    if (event.button != Button1)
        return;

    if (event.y < 40) {

        if (event.x < 45) {
            changeMonth(-1);

        } else if (event.x > m_width - 45) {
            changeMonth(1);

        } else {
            // Return to the current month.
            const time_t now = time(0);
            const struct tm *today = localtime(&now);

            if (today) {
                m_year = today->tm_year + 1900;
                m_month = today->tm_mon;

                redraw();
            }
        }
    return;
    }
    std::tm day;
    if (dateAt(event.x, event.y, day) < 0)
        return;

    if (!m_note_editor)
        m_note_editor.reset(new NoteEditor(*this));

    m_note_editor->show(day);
}

int ValanCalendar::moonRadius() const {

    if (!m_theme.moonVisible())
        return 0;

    // Leave room for the date and calendar notes.
    const int max_diameter = std::min(m_cell_width - 54, m_cell_height - 24);

    const int diameter = std::min(m_theme.moonSize(), max_diameter);

    if (diameter < 8)
        return 0;

    return diameter / 2;
}

void ValanCalendar::hideCalendarTooltip() {
    m_hovered_symbol = -1;

    BScreen *screen = Fluxbox::instance()->searchScreen(
        FbTk::FbWindow::rootWindow(m_display, m_window.window()));

    if (screen)
        screen->hideTooltip(m_window.window());
}

void ValanCalendar::leaveNotifyEvent(XCrossingEvent &event) {
    (void)event;

    hideCalendarTooltip();
}

int ValanCalendar::dateAt(int x, int y, std::tm &day) const {
    x -= m_grid_x + WEEK_WIDTH;
    y -= m_grid_y;

    if (x < 0 || y < 0 || x >= 7 * m_cell_width ||
        y >= m_week_rows * m_cell_height)
        return -1;

    const int index = (y / m_cell_height) * 7 + x / m_cell_width;

    day = {};
    day.tm_year = m_year - 1900;
    day.tm_mon = m_month;
    day.tm_mday = 1;
    day.tm_hour = 12;
    day.tm_isdst = -1;

    if (std::mktime(&day) == static_cast<std::time_t>(-1))
        return -1;

    const int offset = (day.tm_wday + 6) % 7;
    day.tm_mday += index - offset;
    day.tm_isdst = -1;

    if (std::mktime(&day) == static_cast<std::time_t>(-1) ||
        day.tm_mon != m_month)
        return -1;

    return index;
}

void ValanCalendar::motionNotifyEvent(XMotionEvent &event) {
    if (!m_visible || (m_note_editor && m_note_editor->visible())) {
        hideCalendarTooltip();
        return;
    }

    std::tm day;
    const int index = dateAt(event.x, event.y, day);
    if (index < 0) {
        hideCalendarTooltip();
        return;
    }

    const int cx = m_grid_x + WEEK_WIDTH + (index % 7) * m_cell_width;
    const int cy = m_grid_y + (index / 7) * m_cell_height;

    int symbol = -1;
    std::string message;

    // Personal note star.
    if (m_theme.starVisible() &&
        m_notes.hasNote(day.tm_year + 1900, day.tm_mon + 1, day.tm_mday)) {

        const int diameter = std::min(
            m_theme.starSize(), std::min(m_cell_width - 8, m_cell_height - 8));

        const int radius = diameter / 2;

        const int star_x = cx + radius + 4;
        const int star_y = cy + m_cell_height - radius - 4;

        const int dx = event.x - star_x;
        const int dy = event.y - star_y;

        if (radius >= 2 && dx * dx + dy * dy <= radius * radius) {

            symbol = 42 + index;

            message =
                m_notes.lookup(day.tm_year + 1900, day.tm_mon + 1, day.tm_mday);
        }
    }

    // Lunar phase.
    const int radius = moonRadius();

    if (symbol == -1 && radius > 0) {

        const int moon_x = cx + m_cell_width - radius - 8;

        const int moon_y = cy + radius + 4;

        const int dx = event.x - moon_x;
        const int dy = event.y - moon_y;

        if (dx * dx + dy * dy <= radius * radius) {

            symbol = index;

            const double phase = ValanMoon::phase(day.tm_year + 1900,
                                                  day.tm_mon + 1, day.tm_mday);

            char buffer[160];

            std::snprintf(buffer, sizeof(buffer),
                          "%s | Belyst: %.0f %% | Ålder: %.1f dygn",
                          ValanMoon::phaseName(phase),
                          ValanMoon::illumination(phase) * 100.0,
                          phase * 29.530588853);

            message = buffer;
        }
    }
    // Name days over the date number.
    if (symbol == -1 && event.x >= cx + 5 && event.y >= cy + 2 &&
        event.y < cy + 6 + static_cast<int>(m_theme.dayFont().height())) {
        char number[8];
        std::snprintf(number, sizeof(number), "%d", day.tm_mday);
        const int width =
            m_theme.dayFont().textWidth(number, std::strlen(number));

        if (event.x < cx + 15 + width) {
            const auto names =
                m_namedays.lookup(day.tm_mon + 1, day.tm_mday);
            if (!names.empty()) {
                symbol = 84 + index;
                message = "Namnsdag · " + names.front();

                for (std::size_t i = 1; i < names.size(); ++i) {
                    message += (i + 1 == names.size() ? " och " : ", ");
                    message += names[i];
                }
            }
        }
    }
    if (symbol == -1) {
        hideCalendarTooltip();
        return;
    }

    if (m_hovered_symbol == symbol)
        return;

    hideCalendarTooltip();

    BScreen *screen = Fluxbox::instance()->searchScreen(
        FbTk::FbWindow::rootWindow(m_display, m_window.window()));

    if (screen) {

        m_hovered_symbol = symbol;

        screen->showTooltip(m_window.window(), FbTk::BiDiString(message));
    }
}

void ValanCalendar::updateCalendarGeometry() {

    struct tm first = {};

    first.tm_year = m_year - 1900;
    first.tm_mon = m_month;
    first.tm_mday = 1;
    first.tm_hour = 12;
    first.tm_isdst = -1;

    if (mktime(&first) == static_cast<time_t>(-1))
        return;

    const int offset = (first.tm_wday + 6) % 7;

    struct tm last = first;

    last.tm_mon += 1;
    last.tm_mday = 0;
    last.tm_isdst = -1;

    if (mktime(&last) == static_cast<time_t>(-1))
        return;

    const int days = last.tm_mday;

    m_week_rows = (offset + days + 6) / 7;

    m_week_rows = std::max(4, std::min(6, m_week_rows));

    m_cell_height = std::max(1, (m_height - m_grid_y - 30) / m_week_rows);
}

void ValanCalendar::redraw() {

    if (!m_visible || !m_gc)
        return;

    updateCalendarGeometry();

    Window win = m_window.window();

    const int week_width = 48;
    const int screen = m_window.screenNumber();

    XClearWindow(m_display, win);

    XSetForeground(m_display, m_gc, m_theme.dayColor().pixel());

    // Golden outer border.
    XSetForeground(m_display, m_gc, m_theme.borderColor().pixel());

    XDrawRectangle(m_display, win, m_gc, 0, 0, m_width - 1, m_height - 1);

    // Month and year.
    XSetForeground(m_display, m_gc, m_theme.headingColor().pixel());

    char heading[64];

    std::snprintf(heading, sizeof(heading), "%s %d", months[m_month], m_year);

    drawCentered(m_window, m_gc, m_theme.headingFont(), m_width / 2, 25,
                 heading);

    // Navigation arrows.
    drawCentered(m_window, m_gc, m_theme.headingFont(), 24, 25, "<");

    drawCentered(m_window, m_gc, m_theme.headingFont(), m_width - 24, 25, ">");

    XDrawLine(m_display, win, m_gc, 12, 32, m_width - 12, 32);

    // Week number heading.
    drawCentered(m_window, m_gc, m_theme.noteFont(), m_grid_x + week_width / 2,
                 60, days[0]);

    // Weekday headings.
    for (int col = 0; col < 7; ++col) {

        XSetForeground(m_display, m_gc,
                       col == 6 ? m_theme.holidayColor().pixel()
                                : m_theme.dayColor().pixel());

        const int cx = m_grid_x + week_width + col * m_cell_width;

        drawCentered(m_window, m_gc, m_theme.noteFont(), cx + m_cell_width / 2,
                     60, days[col + 1]);
    }

    // Find the Monday of the first week.
    struct tm first = {};

    first.tm_year = m_year - 1900;
    first.tm_mon = m_month;
    first.tm_mday = 1;
    first.tm_hour = 12;
    first.tm_isdst = -1;

    if (mktime(&first) == static_cast<time_t>(-1))
        return;

    const int offset = (first.tm_wday + 6) % 7;

    first.tm_mday -= offset;
    first.tm_isdst = -1;

    mktime(&first);

    // Today's date.
    const time_t now = time(0);
    struct tm *local = localtime(&now);

    if (!local)
        return;

    const struct tm today = *local;

    // Draw six calendar weeks.
    for (int row = 0; row < m_week_rows; ++row) {

        struct tm monday = first;

        monday.tm_mday += row * 7;
        monday.tm_isdst = -1;

        mktime(&monday);

        const int cy = m_grid_y + row * m_cell_height;

        char week[8];

        strftime(week, sizeof(week), "%V", &monday);

        XSetForeground(m_display, m_gc, m_theme.inactiveColor().pixel());

        drawCentered(
            m_window, m_gc, m_theme.noteFont(), m_grid_x + week_width / 2,
            cy + m_cell_height / 2 + m_theme.noteFont().ascent() / 2, week);

        for (int col = 0; col < 7; ++col) {

            struct tm day = monday;

            day.tm_mday += col;
            day.tm_isdst = -1;

            mktime(&day);

            const int cx = m_grid_x + week_width + col * m_cell_width;

            const bool current_month = day.tm_mon == m_month;

            const bool is_today = day.tm_year == today.tm_year &&
                                  day.tm_mon == today.tm_mon &&
                                  day.tm_mday == today.tm_mday;

            // Calendar cell border.
            XSetForeground(m_display, m_gc, m_theme.gridColor().pixel());

            XDrawRectangle(m_display, win, m_gc, cx, cy, m_cell_width,
                           m_cell_height);

            const auto holiday = ValanHolidays::lookup(
                day.tm_year + 1900, day.tm_mon + 1, day.tm_mday);

            unsigned long color = m_theme.dayColor().pixel();

            if (!current_month)
                color = m_theme.inactiveColor().pixel();
            else if (holiday.red_day)
                color = m_theme.holidayColor().pixel();

            char number[8];

            std::snprintf(number, sizeof(number), "%d", day.tm_mday);

            const int text_x = cx + 10;

            const int text_y = cy + 4 + m_theme.dayFont().ascent();

            // Highlight today's date.
            if (is_today) {

                const int number_width =
                    m_theme.dayFont().textWidth(number, std::strlen(number));

                XSetForeground(m_display, m_gc,
                               m_theme.todayBackgroundColor().pixel());

                XFillRectangle(m_display, win, m_gc, cx + 5, cy + 2,
                               number_width + 10,
                               m_theme.dayFont().height() + 4);

                color = m_theme.todayTextColor().pixel();
            }

            // Date in the upper left corner.
            XSetForeground(m_display, m_gc, color);

            m_theme.dayFont().drawText(m_window, screen, m_gc, number,
                                       std::strlen(number), text_x, text_y);
            // ValanWM: daily lunar phase.
            const int radius = moonRadius();

            if (current_month && radius > 0) {

                const double phase = ValanMoon::phase(
                    day.tm_year + 1900, day.tm_mon + 1, day.tm_mday);

                drawMoon(m_display, win, m_gc, cx + m_cell_width - radius - 8,
                         cy + radius + 4, radius, phase,
                         m_theme.moonLightColor().pixel(),
                         m_theme.moonDarkColor().pixel(),
                         m_theme.moonBorderColor().pixel());
            }
            // ValanWM: personal note indicator.
            if (current_month && m_theme.starVisible() &&
                m_notes.hasNote(day.tm_year + 1900, day.tm_mon + 1,
                                day.tm_mday)) {

                const int diameter =
                    std::min(m_theme.starSize(),
                             std::min(m_cell_width - 8, m_cell_height - 8));

                const int star_radius = diameter / 2;

                if (star_radius >= 2) {

                    drawStar(m_display, win, m_gc, cx + star_radius + 4,
                             cy + m_cell_height - star_radius - 4, star_radius,
                             m_theme.starColor().pixel());
                }
            }
            // Swedish holidays.
            if (current_month && holiday.name) {
                const int baseline =
                    text_y + m_theme.dayFont().height() -
                    m_theme.dayFont().ascent() + m_theme.noteFont().ascent();

                XSetForeground(m_display, m_gc,
                               holiday.red_day ? m_theme.holidayColor().pixel()
                                               : m_theme.dayColor().pixel());

                drawWrappedCentered(
                    m_window, m_gc, m_theme.noteFont(), cx + m_cell_width / 2,
                    baseline, m_cell_width - 12, cy + m_cell_height - 2,
                    holiday.name);
            }
        }
    }

    // Footer.
    XSetForeground(m_display, m_gc, m_theme.dayColor().pixel());

    XDrawLine(m_display, win, m_gc, 12, m_height - 24, m_width - 10,
              m_height - 24);

    drawCentered(m_window, m_gc, m_theme.noteFont(), m_width / 2, m_height - 10,
                 "ValanCalendar");
}

void ValanCalendar::renderTheme() {
    hideCalendarTooltip();
    XSetWindowBackground(m_display, m_window.window(),
                         m_theme.backgroundColor().pixel());
    if (m_note_editor && m_note_editor->visible()) m_note_editor->renderTheme();
    if (m_visible)
        redraw();
}
