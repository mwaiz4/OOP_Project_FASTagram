#include "ui/widgets/Toggle.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Paint.h"

#include <algorithm>

Toggle::Toggle(bool on)
    : on_(on), changed_(false), knob_(on ? 1.0f : 0.0f) {}

bool Toggle::is_on() const { return on_; }

void Toggle::set_on(bool on) {
    on_ = on;
}

bool Toggle::changed() const { return changed_; }
void Toggle::set_on_change(std::function<void(bool)> on_change) { on_change_ = std::move(on_change); }

void Toggle::update(float seconds) {
    Widget::update(seconds);
    changed_ = false;
    if (visible_ && enabled_ && Input::clicked(bounds_)) {
        on_ = !on_;
        changed_ = true;
        if (on_change_) {
            on_change_(on_);
        }
    }
    const float target = on_ ? 1.0f : 0.0f;
    const float step = seconds * 8.0f;
    knob_ = knob_ < target ? std::min(target, knob_ + step) : std::max(target, knob_ - step);
}

void Toggle::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    const Rectangle track{bounds_.x + bounds_.width - 48.0f, bounds_.y + (bounds_.height - 26.0f) / 2.0f,
                          48.0f, 26.0f};
    Paint::panel(track, Paint::blend(theme.border, theme.accent, knob_), 13.0f);
    const Vector2 knob{track.x + 13.0f + knob_ * 22.0f, track.y + 13.0f};
    DrawCircleV(knob, 10.0f, WHITE);
}
