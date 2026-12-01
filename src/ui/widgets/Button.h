#pragma once

#include "ui/widgets/Widget.h"

#include <functional>
#include <string>

// A clickable button with a label. clicked() reports a click this frame; an
// optional callback runs as well.
class Button : public Widget {
public:
    enum class Style { Primary, Outline, Ghost, Danger };

    explicit Button(const std::string& label = "", Style style = Style::Primary);

    void set_label(const std::string& label);
    const std::string& label() const;
    void set_style(Style style);
    void set_on_click(std::function<void()> on_click);
    void set_font_size(float size);

    bool clicked() const;

    void update(float seconds) override;
    void draw() const override;

protected:
    std::string label_;
    Style style_;
    float font_size_;
    bool clicked_;
    std::function<void()> on_click_;
};
