#include "ui/widgets/Modal.h"
#include "core/Array.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Layout.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

Modal::Modal()
    : open_(false), kind_(Kind::Alert), primary_("OK"), secondary_("Cancel", Button::Style::Outline),
      input_("", 200) {}

void Modal::open(Kind kind, const std::string& title, const std::string& message) {
    open_ = true;
    kind_ = kind;
    title_ = title;
    message_ = message;
    options_.clear();
    option_actions_.clear();
    on_yes_ = nullptr;
    on_submit_ = nullptr;
}

void Modal::confirm(const std::string& title, const std::string& message, const std::string& yes_label,
                    bool danger, std::function<void()> on_yes) {
    open(Kind::Confirm, title, message);
    primary_.set_label(yes_label);
    primary_.set_style(danger ? Button::Style::Danger : Button::Style::Primary);
    secondary_.set_label("Cancel");
    on_yes_ = std::move(on_yes);
}

void Modal::prompt(const std::string& title, const std::string& initial, std::size_t max_length,
                   std::function<void(const std::string&)> on_submit) {
    open(Kind::Prompt, title, "");
    input_.set_max_length(max_length);
    input_.set_text(initial);
    input_.set_multiline(true);
    input_.set_show_counter(true);
    input_.focus();
    primary_.set_label("Save");
    primary_.set_style(Button::Style::Primary);
    secondary_.set_label("Cancel");
    on_submit_ = std::move(on_submit);
}

void Modal::alert(const std::string& title, const std::string& message) {
    open(Kind::Alert, title, message);
    primary_.set_label("OK");
    primary_.set_style(Button::Style::Primary);
}

void Modal::choices(const std::string& title,
                    const Array<std::pair<std::string, std::function<void()>>>& options) {
    open(Kind::Choices, title, "");
    for (const auto& option : options) {
        options_.push_back(std::make_unique<Button>(option.first, Button::Style::Outline));
        option_actions_.push_back(option.second);
    }
    secondary_.set_label("Cancel");
}

bool Modal::is_open() const { return open_; }

void Modal::close() {
    open_ = false;
    input_.blur();
}

void Modal::layout() {
    const Rectangle column = Layout::column();
    const float width = column.width - 48.0f;
    const float x = column.x + 24.0f;
    float height = 70.0f;
    if (!message_.empty()) {
        height += Typography::wrapped_height(message_, width - 40.0f, 16.0f) + 12.0f;
    }
    if (kind_ == Kind::Prompt) height += 132.0f;
    if (kind_ == Kind::Choices) height += static_cast<float>(options_.size()) * 52.0f;
    height += 60.0f;
    const float y = column.y + (column.height - height) / 2.0f;
    bounds_ = Rectangle{x, y, width, height};

    float cursor = y + 60.0f + (message_.empty() ? 0.0f
                                                 : Typography::wrapped_height(message_, width - 40.0f, 16.0f) + 12.0f);
    if (kind_ == Kind::Prompt) {
        input_.set_bounds(Rectangle{x + 20.0f, cursor, width - 40.0f, 120.0f});
        cursor += 132.0f;
    }
    for (auto& option : options_) {
        option->set_bounds(Rectangle{x + 20.0f, cursor, width - 40.0f, 44.0f});
        cursor += 52.0f;
    }
    const float button_y = y + height - 60.0f;
    if (kind_ == Kind::Alert) {
        primary_.set_bounds(Rectangle{x + 20.0f, button_y, width - 40.0f, 42.0f});
        secondary_.set_visible(false);
        primary_.set_visible(true);
    } else if (kind_ == Kind::Choices) {
        secondary_.set_bounds(Rectangle{x + 20.0f, button_y, width - 40.0f, 42.0f});
        secondary_.set_visible(true);
        primary_.set_visible(false);
    } else {
        const float half = (width - 52.0f) / 2.0f;
        secondary_.set_bounds(Rectangle{x + 20.0f, button_y, half, 42.0f});
        primary_.set_bounds(Rectangle{x + 32.0f + half, button_y, half, 42.0f});
        secondary_.set_visible(true);
        primary_.set_visible(true);
    }
}

void Modal::update(float seconds) {
    if (!open_) {
        return;
    }
    layout();
    if (kind_ == Kind::Prompt) {
        input_.update(seconds);
    }
    for (std::size_t i = 0; i < options_.size(); ++i) {
        options_[i]->update(seconds);
        if (options_[i]->clicked()) {
            const std::function<void()> action = option_actions_[i];
            close();
            if (action) action();
            return;
        }
    }
    primary_.update(seconds);
    secondary_.update(seconds);
    const bool submit = primary_.clicked() || (kind_ == Kind::Prompt && input_.submitted());
    if (submit) {
        // Copy the callbacks: they may open a new dialog in this same object.
        const auto on_yes = on_yes_;
        const auto on_submit = on_submit_;
        const std::string text = input_.text();
        close();
        if (on_yes) on_yes();
        if (on_submit) on_submit(text);
        return;
    }
    if (secondary_.clicked() || (Input::pressed_anywhere() && !Input::hover(bounds_))) {
        close();
    }
    Input::consume_click();  // nothing behind the dialog reacts
}

void Modal::draw() const {
    if (!open_) {
        return;
    }
    const Theme& theme = Theme::get();
    DrawRectangleRec(Layout::column(), theme.shadow);
    Paint::panel(bounds_, theme.surface, 18.0f);
    Typography::draw(title_, bounds_.x + 20.0f, bounds_.y + 22.0f, 20.0f, theme.text, true);
    if (!message_.empty()) {
        Typography::draw_wrapped(message_, bounds_.x + 20.0f, bounds_.y + 58.0f, bounds_.width - 40.0f, 16.0f,
                                 theme.text_muted);
    }
    if (kind_ == Kind::Prompt) {
        input_.draw();
    }
    for (const auto& option : options_) {
        option->draw();
    }
    primary_.draw();
    secondary_.draw();
}
