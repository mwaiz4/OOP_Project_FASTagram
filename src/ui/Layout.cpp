#include "ui/Layout.h"

#include <algorithm>

Rectangle Layout::window_{0.0f, 0.0f, kColumnWidth, 820.0f};
Rectangle Layout::column_{0.0f, 0.0f, kColumnWidth, 820.0f};
bool Layout::overlay_ = false;

void Layout::update() {
    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight());
    const float column_width = std::min(width, kColumnWidth);
    window_ = Rectangle{0.0f, 0.0f, width, height};
    column_ = Rectangle{(width - column_width) / 2.0f, 0.0f, column_width, height};
}

Rectangle Layout::window() { return window_; }

Rectangle Layout::column() { return column_; }

Rectangle Layout::top_bar() {
    return Rectangle{column_.x, column_.y, column_.width, kTopBar};
}

Rectangle Layout::bottom_bar() {
    return Rectangle{column_.x, column_.y + column_.height - kBottomBar, column_.width, kBottomBar};
}

Rectangle Layout::content(bool with_bottom_bar) {
    const float bottom = with_bottom_bar ? kBottomBar : 0.0f;
    return Rectangle{column_.x, column_.y + kTopBar, column_.width,
                     column_.height - kTopBar - bottom};
}

bool Layout::overlay() { return overlay_; }
void Layout::toggle_overlay() { overlay_ = !overlay_; }
