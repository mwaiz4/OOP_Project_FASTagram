#pragma once

#include "ui/widgets/Button.h"

// A pill that can be selected: tabs, post kinds, filters and sort orders.
class Chip : public Button {
public:
    explicit Chip(const std::string& label = "");

    void set_selected(bool selected);
    bool selected() const;
    // Width that fits the label.
    float preferred_width() const;

    void draw() const override;

private:
    bool selected_;
};
