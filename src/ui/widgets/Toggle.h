#pragma once

#include "ui/widgets/Widget.h"

#include <functional>

// An on/off switch.
class Toggle : public Widget {
public:
    explicit Toggle(bool on = false);

    bool is_on() const;
    void set_on(bool on);
    bool changed() const;  // flipped by a click this frame
    void set_on_change(std::function<void(bool)> on_change);

    void update(float seconds) override;
    void draw() const override;

private:
    bool on_;
    bool changed_;
    float knob_;  // 0..1, animates toward on_
    std::function<void(bool)> on_change_;
};
