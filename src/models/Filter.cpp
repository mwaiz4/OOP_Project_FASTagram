#include "models/Filter.h"

#include <algorithm>

Filter::Filter(float strength)
    : strength_(0.0f) {
    set_strength(strength);
}

Filter::~Filter() = default;

float Filter::strength() const { return strength_; }

Filter& Filter::set_strength(float strength) {
    strength_ = std::min(1.0f, std::max(-1.0f, strength));
    return *this;
}

unsigned char Filter::to_byte(float value) {
    return static_cast<unsigned char>(std::min(255.0f, std::max(0.0f, value + 0.5f)));
}
