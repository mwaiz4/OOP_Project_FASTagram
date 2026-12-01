#include "ui/widgets/Toast.h"

#include "core/Theme.h"
#include "ui/Layout.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

#include <algorithm>

Toast::Toast()
    : remaining_(0.0f), action_("", Button::Style::Ghost) {}

void Toast::show(const std::string& message, float seconds) {
    message_ = message;
    remaining_ = seconds;
    on_action_ = nullptr;
    action_.set_visible(false);
}

void Toast::show_with_action(const std::string& message, const std::string& action_label,
                             std::function<void()> action, float seconds) {
    message_ = message;
    remaining_ = seconds;
    on_action_ = std::move(action);
    action_.set_label(action_label);
    action_.set_visible(true);
}

bool Toast::is_showing() const { return remaining_ > 0.0f; }
void Toast::hide() { remaining_ = 0.0f; }

void Toast::update(float seconds) {
    if (remaining_ <= 0.0f) {
        return;
    }
    remaining_ -= seconds;
    const Rectangle column = Layout::column();
    const float width = column.width - 32.0f;
    bounds_ = Rectangle{column.x + 16.0f, column.y + column.height - Layout::kBottomBar - 64.0f, width, 48.0f};
    action_.set_bounds(Rectangle{bounds_.x + width - 92.0f, bounds_.y + 6.0f, 84.0f, 36.0f});
    action_.update(seconds);
    if (action_.visible() && action_.clicked()) {
        const auto action = on_action_;
        hide();
        if (action) action();
    }
}

void Toast::draw() const {
    if (remaining_ <= 0.0f) {
        return;
    }
    const Theme& theme = Theme::get();
    const float alpha = std::min(1.0f, remaining_ * 4.0f);
    Paint::panel(bounds_, Fade(theme.text, 0.92f * alpha), 12.0f);
    const float text_width = bounds_.width - (action_.visible() ? 116.0f : 32.0f);
    Typography::draw(Typography::ellipsize(message_, 15.0f, text_width), bounds_.x + 16.0f, bounds_.y + 15.0f, 15.0f,
                     Fade(theme.surface, alpha));
    if (action_.visible()) {
        Typography::draw_centered(action_.label(), action_.bounds(), 15.0f, Fade(theme.accent, alpha), true);
    }
}
