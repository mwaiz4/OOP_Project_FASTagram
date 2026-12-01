#include "ui/screens/Screen.h"

#include "ui/Layout.h"
#include "ui/screens/ScreenManager.h"

Screen::Screen(AppContext& ctx, ScreenManager& screens)
    : ctx_(ctx), screens_(screens) {}

Screen::~Screen() = default;

std::string Screen::title() const { return ""; }
bool Screen::shows_bottom_bar() const { return true; }
void Screen::on_show() {}
void Screen::update_top_bar(Rectangle, float) {}
void Screen::draw_top_bar(Rectangle) const {}

Rectangle Screen::content() const {
    return Layout::content(screens_.in_main() && shows_bottom_bar());
}
