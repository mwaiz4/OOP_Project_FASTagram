#pragma once

#include "ui/Icons.h"
#include "ui/widgets/Button.h"

// A button drawn as an icon, with an optional tooltip and count badge.
class IconButton : public Button {
public:
    explicit IconButton(Icon icon, const std::string& tooltip = "");

    void set_icon(Icon icon);
    void set_filled(bool filled);
    void set_color(Color color);   // overrides the theme text colour
    void use_theme_color();
    void set_badge(int count);
    void set_icon_scale(float scale);

    void draw() const override;

private:
    Icon icon_;
    bool filled_;
    bool custom_color_;
    Color color_;
    int badge_;
    float scale_;
};
