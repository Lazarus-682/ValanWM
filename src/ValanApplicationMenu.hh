#ifndef VALANAPPLICATIONMENU_HH
#define VALANAPPLICATIONMENU_HH

#include "FbTk/FbString.hh"

class BScreen;

namespace FbTk {
class Menu;
}

void insertValanApplicationMenu(FbTk::Menu &parent, BScreen &screen,
                                const FbTk::FbString &label);

#endif
