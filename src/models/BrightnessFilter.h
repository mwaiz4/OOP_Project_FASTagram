#pragma once

#include "models/Filter.h"

// Adds light (strength > 0) or darkens (strength < 0).
class BrightnessFilter : public Filter {
public:
    explicit BrightnessFilter(float strength = 0.25f);

    void operator()(Picture& picture) const override;
    Filter* clone() const override;
    std::string name() const override;
};
