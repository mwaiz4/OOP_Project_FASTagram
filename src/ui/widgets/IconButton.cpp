#include "ui/widgets/IconButton.h"

#include "core/Theme.h"
#include "ui/Paint.h"

#include <algorithm>

IconButton::IconButton(Icon icon, const std::string& tooltip)
    : Button("", Style::Ghost), icon_(icon), filled_(false), custom_color_(false),
      color_(BLACK), badge_(0), scale_(0.6f) {
    set_tooltip(tooltip);
}

void IconButton::set_icon(Icon icon) { icon_ = icon; }
void IconButton::set_filled(bool filled) { filled_ = filled; }

void IconButton::set_color(Color color) {
    color_ = color;
    custom_color_ = true;
}

void IconButton::use_theme_color() { custom_color_ = false; }
void IconButton::set_badge(int count) { badge_ = count; }
void IconButton::set_icon_scale(float scale) { scale_ = scale; }

void IconButton::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    if (hovered_ && enabled_) {
        DrawCircleV(Vector2{bounds_.x + bounds_.width / 2.0f, bounds_.y + bounds_.height / 2.0f},
                    std::min(bounds_.width, bounds_.height) / 2.0f, theme.surface_alt);
    }
    Color color = custom_color_ ? color_ : theme.text;
    if (!enabled_) {
        color = Fade(color, 0.4f);
    }
    const Vector2 center{bounds_.x + bounds_.width / 2.0f, bounds_.y + bounds_.height / 2.0f};
    Icons::draw(icon_, center, std::min(bounds_.width, bounds_.height) * scale_, color, filled_);
    if (badge_ > 0) {
        Paint::badge_count(Vector2{bounds_.x + bounds_.width * 0.78f, bounds_.y + bounds_.height * 0.22f},
                           badge_);
    }
}
