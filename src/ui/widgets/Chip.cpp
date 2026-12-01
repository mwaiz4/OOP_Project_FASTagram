#include "ui/widgets/Chip.h"

#include "core/Theme.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

Chip::Chip(const std::string& label)
    : Button(label, Style::Outline), selected_(false) {
    font_size_ = 14.0f;
}

void Chip::set_selected(bool selected) { selected_ = selected; }
bool Chip::selected() const { return selected_; }

float Chip::preferred_width() const {
    return Typography::measure(label_, font_size_, true) + 28.0f;
}

void Chip::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    const float radius = bounds_.height / 2.0f;
    if (selected_) {
        Paint::panel(bounds_, theme.text, radius);
        Typography::draw_centered(label_, bounds_, font_size_, theme.surface, true);
        return;
    }
    Paint::panel(bounds_, hovered_ && enabled_ ? theme.surface_alt : theme.surface, radius);
    Paint::outline(bounds_, theme.border, radius, 1.2f);
    Typography::draw_centered(label_, bounds_, font_size_, enabled_ ? theme.text : theme.text_muted, true);
}
