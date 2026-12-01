#include "ui/widgets/Button.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

Button::Button(const std::string& label, Style style)
    : label_(label), style_(style), font_size_(16.0f), clicked_(false) {}

void Button::set_label(const std::string& label) { label_ = label; }
const std::string& Button::label() const { return label_; }
void Button::set_style(Style style) { style_ = style; }
void Button::set_on_click(std::function<void()> on_click) { on_click_ = std::move(on_click); }
void Button::set_font_size(float size) { font_size_ = size; }
bool Button::clicked() const { return clicked_; }

void Button::update(float seconds) {
    Widget::update(seconds);
    clicked_ = visible_ && enabled_ && Input::clicked(bounds_);
    if (clicked_ && on_click_) {
        on_click_();
    }
}

void Button::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    const float radius = bounds_.height / 2.0f;
    Color text = theme.text;
    switch (style_) {
    case Style::Primary:
        Paint::panel(bounds_, hovered_ && enabled_ ? Paint::blend(theme.accent, theme.text, 0.15f) : theme.accent,
                     radius);
        text = theme.accent_text;
        break;
    case Style::Danger:
        Paint::panel(bounds_, hovered_ && enabled_ ? Paint::blend(theme.danger, theme.text, 0.15f) : theme.danger,
                     radius);
        text = WHITE;
        break;
    case Style::Outline:
        Paint::panel(bounds_, hovered_ && enabled_ ? theme.surface_alt : theme.surface, radius);
        Paint::outline(bounds_, theme.border, radius, 1.5f);
        break;
    case Style::Ghost:
        if (hovered_ && enabled_) {
            Paint::panel(bounds_, theme.surface_alt, radius);
        }
        text = theme.accent;
        break;
    }
    if (!enabled_) {
        text = Fade(text, 0.45f);
    }
    Typography::draw_centered(Typography::ellipsize(label_, font_size_, bounds_.width - 12.0f, true),
                              bounds_, font_size_, text, true);
}
