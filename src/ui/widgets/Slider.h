#pragma once

#include "ui/widgets/Widget.h"

#include <functional>

// A horizontal slider between a minimum and a maximum.
class Slider : public Widget {
public:
    Slider(float minimum = 0.0f, float maximum = 1.0f, float value = 0.5f);

    float value() const;
    void set_value(float value);
    bool changed() const;      // moved this frame
    bool released() const;     // the drag ended this frame
    void set_on_change(std::function<void(float)> on_change);

    void update(float seconds) override;
    void draw() const override;

private:
    float minimum_;
    float maximum_;
    float value_;
    bool dragging_;
    bool changed_;
    bool released_;
    std::function<void(float)> on_change_;
};
