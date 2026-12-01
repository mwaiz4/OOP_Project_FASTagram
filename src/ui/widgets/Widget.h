#pragma once

#include "raylib.h"

#include <string>

// The base of every control (T2). Hover, the hand or text cursor and the
// tooltip are written once here and inherited by every widget; each widget
// only says how it draws itself and what its cursor is.
class Widget {
public:
    Widget();
    virtual ~Widget();

    void set_bounds(Rectangle bounds);
    Rectangle bounds() const;
    void set_visible(bool visible);
    bool visible() const;
    void set_enabled(bool enabled);
    bool enabled() const;
    void set_tooltip(const std::string& tooltip);
    bool hovered() const;

    virtual void update(float seconds);
    virtual void draw() const = 0;
    virtual bool hit_test(Vector2 point) const;

protected:
    virtual int hover_cursor() const;  // the cursor shown while hovered

    Rectangle bounds_;
    bool visible_;
    bool enabled_;
    bool hovered_;
    float hover_time_;
    std::string tooltip_;
};
