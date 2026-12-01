#include "ui/widgets/Slider.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Paint.h"

#include <algorithm>

Slider::Slider(float minimum, float maximum, float value)
    : minimum_(minimum), maximum_(maximum), value_(value), dragging_(false), changed_(false),
      released_(false) {}

float Slider::value() const { return value_; }

void Slider::set_value(float value) {
    value_ = std::min(maximum_, std::max(minimum_, value));
}

bool Slider::changed() const { return changed_; }
bool Slider::released() const { return released_; }
void Slider::set_on_change(std::function<void(float)> on_change) { on_change_ = std::move(on_change); }

void Slider::update(float seconds) {
    Widget::update(seconds);
    changed_ = false;
    released_ = false;
    if (!visible_ || !enabled_) {
        dragging_ = false;
        return;
    }
    if (Input::clicked(bounds_)) {
        dragging_ = true;
    }
    if (dragging_) {
        Input::request_cursor(MOUSE_CURSOR_RESIZE_EW);
        const float ratio = (Input::mouse().x - bounds_.x - 10.0f) / std::max(1.0f, bounds_.width - 20.0f);
        const float next = minimum_ + std::min(1.0f, std::max(0.0f, ratio)) * (maximum_ - minimum_);
        if (next != value_) {
            value_ = next;
            changed_ = true;
            if (on_change_) {
                on_change_(value_);
            }
        }
        if (!Input::mouse_down()) {
            dragging_ = false;
            released_ = true;
        }
    }
}

void Slider::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    const float y = bounds_.y + bounds_.height / 2.0f;
    const float ratio = (value_ - minimum_) / std::max(0.0001f, maximum_ - minimum_);
    const float left = bounds_.x + 10.0f;
    const float width = bounds_.width - 20.0f;
    Paint::panel(Rectangle{left, y - 2.0f, width, 4.0f}, theme.border, 2.0f);
    Paint::panel(Rectangle{left, y - 2.0f, width * ratio, 4.0f}, theme.accent, 2.0f);
    const Vector2 knob{left + width * ratio, y};
    DrawCircleV(knob, dragging_ || hovered_ ? 10.0f : 9.0f, theme.accent);
    DrawCircleV(knob, 4.0f, theme.surface);
}
