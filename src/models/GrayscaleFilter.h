#pragma once

#include "models/Filter.h"

// Moves colours toward grey; strength 1 = fully grey.
class GrayscaleFilter : public Filter {
public:
    explicit GrayscaleFilter(float strength = 1.0f);

    void operator()(Picture& picture) const override;
    Filter* clone() const override;
    std::string name() const override;
};
