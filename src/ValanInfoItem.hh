// SPDX-License-Identifier: MIT
#ifndef VALAN_INFO_ITEM_HH
#define VALAN_INFO_ITEM_HH

#include "FbTk/MenuTheme.hh"
#include "FbTk/MenuItem.hh"

// Read-only information uses the help theme's high-contrast label colour.
class ValanInfoItem final : public FbTk::MenuItem {
public:
    explicit ValanInfoItem(const FbTk::FbString &text) : FbTk::MenuItem(text) {
        setEnabled(false);
    }

private:
    const FbTk::GContext &textGC(const FbTk::MenuTheme &theme) const override {
        return theme.labelTextGC();
    }
};

#endif
