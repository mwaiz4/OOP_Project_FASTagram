#pragma once

#include "models/Filter.h"

// Box blur; strength 1 = radius of 8 pixels.
class BlurFilter : public Filter {
public:
    explicit BlurFilter(float strength = 0.3f);

    void operator()(Picture& picture) const override;
    Filter* clone() const override;
    std::string name() const override;

    int radius() const;
};
