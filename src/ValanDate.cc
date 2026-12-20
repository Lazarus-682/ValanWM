#include "ValanDate.hh"

#include "FbTk/App.hh"
#include "FbTk/EventManager.hh"
#include "FbTk/SimpleCommand.hh"
#include "FbTk/FbTime.hh"

#include <algorithm>
#include <ctime>
#include <cstdio>
#include <vector>
namespace {

unsigned int datePixels(unsigned int height) {
    return height >= 192 ? 24 : height >= 120 ? 20 : height >= 92 ? 18 : 0;
}

const char *weekdays[] = {"S\366ndag", "M\345ndag", "Tisdag",   "Onsdag",
                          "Torsdag",   "Fredag",    "L\366rdag"};

const char *months[] = {"januari",   "februari", "mars",     "april",
                        "maj",       "juni",     "juli",     "augusti",
                        "september", "oktober",  "november", "december"};

unsigned long getColor(Display *dpy, Colormap cmap, const char *name,
                       unsigned long fallback) {
    XColor color, exact;

    if (XAllocNamedColor(dpy, cmap, name, &color, &exact))
        return color.pixel;

    return fallback;
}

} // namespace

ValanDate::ValanDate(const FbTk::FbWindow &parent)
    : ToolbarItem(ToolbarItem::FIXED),
      m_window(parent, 0, 0, 160, 96, ExposureMask | ButtonPressMask),
      m_display(FbTk::App::instance()->display()), m_gc(0), m_font(0),
      m_black(0), m_gold(0), m_visible(false),
      m_calendar(parent.screenNumber()) {

    XWindowAttributes attr;

    XGetWindowAttributes(m_display, m_window.window(), &attr);

    m_black = getColor(m_display, attr.colormap, "#101010", 0);

    m_gold = getColor(m_display, attr.colormap, "#D4AF37", 0xFFFFFF);

    m_gc = XCreateGC(m_display, m_window.window(), 0, 0);

    m_font = XLoadQueryFont(
        m_display, "-misc-fixed-medium-r-normal--15-*-*-*-*-*-iso8859-1");

    if (!m_font)
        m_font = XLoadQueryFont(m_display, "fixed");

    if (m_font)
        XSetFont(m_display, m_gc, m_font->fid);

    // Inherit the toolbar background.
    XSetWindowBackgroundPixmap(m_display, m_window.window(), ParentRelative);

    FbTk::EventManager::instance()->add(*this, m_window.window());

    FbTk::RefCount<FbTk::Command<void>> cmd(
        new FbTk::SimpleCommand<ValanDate>(*this, &ValanDate::updateDate));

    m_timer.setCommand(cmd);
}

ValanDate::~ValanDate() {
    m_timer.stop();

    FbTk::EventManager::instance()->remove(m_window.window());

    if (m_gc)
        XFreeGC(m_display, m_gc);

    if (m_font)
        XFreeFont(m_display, m_font);
}

void ValanDate::move(int x, int y) {
    m_window.move(x, y);
}

void ValanDate::resize(unsigned int w, unsigned int h) {
    m_window.resize(w, h);
    redraw();
}

void ValanDate::moveResize(int x, int y, unsigned int w, unsigned int h) {
    m_window.moveResize(x, y, w, h);
    redraw();
}

void ValanDate::show() {
    m_visible = true;
    m_window.show();
    updateDate();
}

void ValanDate::hide() {
    m_calendar.hide();
    m_visible = false;
    m_timer.stop();
    m_window.hide();
}

unsigned int ValanDate::width() const {
    return m_window.width();
}

unsigned int ValanDate::preferredLength(FbTk::Orientation orient, unsigned int thickness) const {
    if (orient == FbTk::ROT90 || orient == FbTk::ROT270)
        return preferredHeight(thickness);
    return std::max(160u, 10u * datePixels(thickness));
}

unsigned int ValanDate::preferredWidth() const {
    return 160;
}

unsigned int ValanDate::height() const {
    return m_window.height();
}

unsigned int ValanDate::preferredHeight(unsigned int thickness) const {

    if (!m_font)
        return thickness;

    const unsigned int line_height = m_font->ascent + m_font->descent + 5;

    return std::max(thickness, 4u * line_height);
}

unsigned int ValanDate::borderWidth() const {
    return m_window.borderWidth();
}

void ValanDate::renderTheme(int alpha) {
    (void)alpha;

    m_calendar.renderTheme();
    redraw();
}

void ValanDate::parentMoved() {
    redraw();
}

void ValanDate::updateSizing() {
    redraw();
}

void ValanDate::exposeEvent(XExposeEvent &event) {
    if (event.count == 0)
        redraw();
}

void ValanDate::updateDate() {
    if (!m_visible)
        return;

    const time_t now = static_cast<time_t>(FbTk::FbTime::system() / 1000000L);

    struct tm *t = localtime(&now);

    if (t) {
        char date[64];
        char week[64];

        std::snprintf(date, sizeof(date), "%d %s", t->tm_mday,
                      months[t->tm_mon]);

        strftime(week, sizeof(week), "Vecka %V - %Y", t);

        if (m_weekday != weekdays[t->tm_wday] || m_date != date ||
            m_week != week) {

            m_weekday = weekdays[t->tm_wday];
            m_date = date;
            m_week = week;

            redraw();
        }
    }

    // Check once per minute.
    m_timer.setTimeout(
        FbTk::FbTime::remainingNext(FbTk::FbTime::system(),
                                    60 * FbTk::FbTime::IN_SECONDS),
        true);
}

void ValanDate::redraw() {
    if (!m_visible || !m_gc || !m_font)
        return;

    XClearWindow(m_display, m_window.window());

    XSetForeground(m_display, m_gc, m_gold);

    const bool vertical =
        orientation() == FbTk::ROT90 || orientation() == FbTk::ROT270;

    std::vector<std::string> lines = {m_weekday, m_date, m_week};

    // Keep the compact core font for narrow and vertical toolbars.
    const unsigned int pixels = vertical ? 0 : datePixels(height());
    if (pixels && !m_weekday.empty()) {
        if (m_loaded_size != pixels) {
            m_loaded_size = m_large_font.load("sans:pixelsize=" + std::to_string(pixels))
                ? pixels : 0;
        }
        if (m_loaded_size == pixels) {
            // The original Swedish weekday strings are Latin-1.
            auto text = lines;
            if (FbTk::Font::utf8()) {
                text[0].clear();
                for (unsigned char c : m_weekday) {
                    if (c < 128) {
                        text[0] += static_cast<char>(c);
                    } else {
                        text[0] += static_cast<char>(0xc0 | (c >> 6));
                        text[0] += static_cast<char>(0x80 | (c & 63));
                    }
                }
            }
            const int line = m_large_font.ascent() + m_large_font.descent();
            const int gap = 5;
            const int block = 3 * line + 2 * gap;
            const bool fits = std::all_of(text.begin(), text.end(),
                [this](const std::string &s) {
                    return m_large_font.textWidth(s.c_str(), s.size()) + 6 <= width();
                });
            if (fits && block <= static_cast<int>(height())) {
                int y = (static_cast<int>(height()) - block) / 2 + m_large_font.ascent();
                for (const auto &s : text) {
                    const int x = (width() - m_large_font.textWidth(s.c_str(), s.size())) / 2;
                    m_large_font.drawText(m_window, m_window.screenNumber(), m_gc,
                                          s.c_str(), s.size(), x, y);
                    y += line + gap;
                }
                return;
            }
        }
    }

    if (vertical) {

        const auto pos = m_week.find(" - ");

        if (pos != std::string::npos) {

            lines[2] = m_week.substr(0, pos);
            lines.push_back(m_week.substr(pos + 3));
        }
    }

    const int line_height = m_font->ascent + m_font->descent + 5;

    const int total_height = static_cast<int>(lines.size()) * line_height;

    const int start_y =
        (static_cast<int>(height()) - total_height) / 2 + m_font->ascent;

    for (size_t i = 0; i < lines.size(); ++i) {

        const int len = lines[i].size();

        const int text_width = XTextWidth(m_font, lines[i].c_str(), len);

        const int x = (static_cast<int>(width()) - text_width) / 2;

        const int y = start_y + static_cast<int>(i) * line_height;

        XDrawString(m_display, m_window.window(), m_gc, x, y, lines[i].c_str(),
                    len);
    }
}

void ValanDate::buttonPressEvent(XButtonEvent &event) {

    if (event.button == Button1)
        m_calendar.toggle(m_window);
}