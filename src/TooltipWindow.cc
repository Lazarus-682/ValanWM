// TooltipWindow.hh
// Copyright (c) 2008 Fluxbox Team (fluxgen at fluxbox dot org)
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
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
// DEALINGS IN THE SOFTWARE.


#include "TooltipWindow.hh"
#include "Screen.hh"
#include "FbWinFrameTheme.hh"
#include "FbTk/ImageControl.hh"
#include "FbTk/GContext.hh"

#include <algorithm>

TooltipWindow::TooltipWindow(
        const FbTk::FbWindow &parent,
        BScreen &screen,
        FbTk::ThemeProxy<FbWinFrameTheme> &theme):
    OSDWindow(parent, screen, theme),
    m_tooltip_theme(screen.screenNumber()),
    m_shape(*this, FbTk::Shape::NONE),
    m_background(),
    m_owner(None),
    m_delay(-1) {

    setWindowRole("fluxbox-tooltip");
    setWindowType("_NET_WM_WINDOW_TYPE_TOOLTIP");

    FbTk::RefCount<FbTk::Command<void> > 
        raisecmd(new FbTk::SimpleCommand<TooltipWindow>(*this, 
                                                        &TooltipWindow::raiseTooltip));
    m_timer.setCommand(raisecmd);
    m_timer.fireOnce(true);

}

void TooltipWindow::showText(
        Window owner,
        const FbTk::BiDiString& text,
        const FbTk::FbWindow *anchor, bool vertical) {

    if (owner == None)
        return;

    if (m_owner != owner) {
        hide();
        m_owner = owner;
    }

    m_lastText = text;

    m_anchored = anchor != nullptr;
    if (anchor) {
        m_vertical = vertical;
        m_near = vertical ? anchor->x() : anchor->y();
        m_far = m_near + int(vertical ? anchor->width() : anchor->height())
                + 2 * int(anchor->borderWidth());
    }

    // Only the honeycomb uses a shorter initial wait. Leave the user's
    // shorter delays and the normal timing of other tools intact.
    const int delay = anchor ? std::min(m_delay, 300) : m_delay;
    if (delay == 0 || isVisible())
        raiseTooltip();
    else {
        m_timer.setTimeout(delay * FbTk::FbTime::IN_MILLISECONDS);
        m_timer.start();
    }
}

void TooltipWindow::raiseTooltip() {

    if (m_owner == None || m_lastText.logical().empty())
        return;

    const FbTk::Font &font = m_tooltip_theme.font();
    const FbTk::Texture &texture = m_tooltip_theme.texture();

    const int padding = m_tooltip_theme.padding();

    const std::string &shape_type =
        m_tooltip_theme.shapeType();

    bool round_left =
        shape_type == "roundleft" ||
        shape_type == "roundboth";

    bool round_right =
        shape_type == "roundright" ||
        shape_type == "roundboth";

    // Calculate the final window dimensions.
    const int h = font.height() + padding * 2 + 6;

    int left_padding = padding + 3;
    int right_padding = padding + 3;

    if (round_left)
        left_padding += h / 2;

    if (round_right)
        right_padding += h / 2;

    int w = font.textWidth(m_lastText) +
            left_padding + right_padding;

    if (round_left || round_right)
        w = std::max(w, h);

    // Locate the pointer.
    Window root_ret, window_ret;
    int rx = 0, ry = 0;
    int wx, wy;
    unsigned int mask;

    if (!XQueryPointer(
            display(),
            screen().rootWindow().window(),
            &root_ret, &window_ret,
            &rx, &ry, &wx, &wy, &mask))
        return;

    const int head = screen().getHead(rx, ry);

    const int head_left = screen().getHeadX(head);
    const int head_top = screen().getHeadY(head);

    const int head_width = screen().getHeadWidth(head);
    const int head_height = screen().getHeadHeight(head);

    const int head_right = head_left + head_width;
    const int head_bottom = head_top + head_height;

    w = std::min(w, head_width);

    if (m_anchored) {
        // Put the tip on the roomier side, outside the tool's input area.
        const int gap = 5;
        if (m_vertical) {
            const bool right = head_right - m_far >= m_near - head_left;
            const int room = (right ? head_right - m_far : m_near - head_left) - gap;
            if (room <= 0) {
                hide();
                return;
            }
            w = std::min(w, room);
            rx = right ? m_far + gap : m_near - gap - w;
            ry -= h / 2;
        } else {
            const bool below = head_bottom - m_far >= m_near - head_top;
            if ((below ? head_bottom - m_far : m_near - head_top) < h + gap) {
                hide();
                return;
            }
            rx -= w / 2;
            ry = below ? m_far + gap : m_near - gap - h;
        }
    } else {
        rx -= w / 2;
        const int yoffset = 10;
        if (ry - yoffset - h >= head_top)
            ry -= yoffset + h;
        else
            ry += yoffset;
    }

    rx = std::max(head_left,
                  std::min(rx, head_right - w));

    ry = std::max(head_top,
                  std::min(ry, head_bottom - h));

    if (w < h || h < 8) {
        round_left = false;
        round_right = false;
    }

    setBorderWidth(0);

    moveResize(rx, ry, w, h);

    // Render a private background without the
    // rectangular metallic bevel.
    FbTk::Texture base(texture);

    base.setType(
        base.type() & ~FbTk::Texture::METALLIC);

    FbTk::FbPixmap background;

    if (base.usePixmap()) {

        Pixmap pm = screen().imageControl().renderImage(
            w, h, base, FbTk::ROT0, false);

        if (pm != None && pm != ParentRelative) {

            background = pm;

            if (background.drawable() == None)
                XFreePixmap(display(), pm);
        }
    }

    // Apply the metallic bevel to the private pixmap.
    if (background.drawable() != None) {

        if (texture.type() & FbTk::Texture::METALLIC) {

            background.renderMetallicBevel(
                screen().screenNumber(),
                round_left,
                round_right);
        }

        setBackgroundPixmap(background.drawable());

    } else {

        setBackgroundColor(texture.color());
    }

    // Replace the previous background after installing
    // the new one.
    m_background = background.release();

    // Apply the rounded window geometry.
    int places = FbTk::Shape::NONE;

    if (round_left)
        places |= FbTk::Shape::ROUNDLEFT;

    if (round_right)
        places |= FbTk::Shape::ROUNDRIGHT;

    m_shape.setPlaces(places);
    m_shape.update();

    // Draw the tooltip text.
    FbTk::GContext text_gc(*this);

    text_gc.setForeground(
        m_tooltip_theme.textColor());

    show();
    clear();

    font.drawText(
        *this,
        screen().screenNumber(),
        text_gc.gc(),
        m_lastText,
        left_padding,
        padding + 3 + font.ascent());
}

void TooltipWindow::updateText(
        Window owner,
        const FbTk::BiDiString& text) {

    if (!ownsTooltip(owner))
        return;

    m_lastText = text;

    if (isVisible())
        raiseTooltip();
}

void TooltipWindow::show() {
    if (isVisible())
        return;
    setVisible(true);
    raise();
    FbTk::FbWindow::show();
}

void TooltipWindow::hide(Window owner) {
    if (ownsTooltip(owner))
        hide();
}

void TooltipWindow::hide() {
    m_timer.stop();
    m_owner = None;
    OSDWindow::hide();
}
