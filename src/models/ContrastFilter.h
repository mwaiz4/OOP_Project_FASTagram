#pragma once

#include "models/Filter.h"

// Spreads colours away from mid-grey (strength > 0) or toward it (< 0).
class ContrastFilter : public Filter {
public:
    explicit ContrastFilter(float strength = 0.3f);

    void operator()(Picture& picture) const override;
    Filter* clone() const override;
    std::string name() const override;
};
