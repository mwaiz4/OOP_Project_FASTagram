#include "core/Theme.h"

Theme Theme::light() {
    Theme t{};
    t.background = Color{232, 234, 240, 255};
    t.surface = Color{255, 255, 255, 255};
    t.surface_alt = Color{241, 243, 247, 255};
    t.text = Color{22, 24, 32, 255};
    t.text_muted = Color{112, 118, 132, 255};
    t.border = Color{221, 225, 233, 255};
    t.accent = Color{25, 92, 196, 255};
    t.accent_text = Color{255, 255, 255, 255};
    t.danger = Color{205, 48, 62, 255};
    t.like = Color{232, 58, 86, 255};
    t.success = Color{34, 146, 90, 255};
    t.warning = Color{214, 140, 20, 255};
    t.bubble_mine = Color{25, 92, 196, 255};
    t.bubble_mine_text = Color{255, 255, 255, 255};
    t.bubble_theirs = Color{236, 238, 243, 255};
    t.shadow = Color{10, 12, 20, 140};
    return t;
}

Theme Theme::dark() {
    Theme t{};
    t.background = Color{8, 9, 12, 255};
    t.surface = Color{20, 22, 28, 255};
    t.surface_alt = Color{33, 36, 45, 255};
    t.text = Color{236, 238, 244, 255};
    t.text_muted = Color{150, 156, 170, 255};
    t.border = Color{48, 52, 63, 255};
    t.accent = Color{92, 160, 255, 255};
    t.accent_text = Color{10, 14, 24, 255};
    t.danger = Color{255, 98, 110, 255};
    t.like = Color{255, 88, 116, 255};
    t.success = Color{70, 200, 130, 255};
    t.warning = Color{240, 180, 60, 255};
    t.bubble_mine = Color{92, 160, 255, 255};
    t.bubble_mine_text = Color{10, 14, 24, 255};
    t.bubble_theirs = Color{40, 44, 54, 255};
    t.shadow = Color{0, 0, 0, 170};
    return t;
}

Theme Theme::current_ = Theme::light();
bool Theme::dark_ = false;

const Theme& Theme::get() { return current_; }
bool Theme::is_dark() { return dark_; }

void Theme::set_dark(bool dark) {
    dark_ = dark;
    current_ = dark ? Theme::dark() : Theme::light();
}

void Theme::toggle() { set_dark(!dark_); }
