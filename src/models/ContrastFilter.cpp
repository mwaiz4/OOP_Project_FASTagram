#include "models/ContrastFilter.h"

#include "core/Picture.h"

ContrastFilter::ContrastFilter(float strength)
    : Filter(strength) {}

void ContrastFilter::operator()(Picture& picture) const {
    const float factor = 1.0f + strength();
    for (int y = 0; y < picture.height(); ++y) {
        for (int x = 0; x < picture.width(); ++x) {
            unsigned char* p = picture.pixel(x, y);
            for (int c = 0; c < 3; ++c) {
                p[c] = to_byte((p[c] - 128.0f) * factor + 128.0f);
            }
        }
    }
}

Filter* ContrastFilter::clone() const { return new ContrastFilter(*this); }
std::string ContrastFilter::name() const { return "Contrast"; }
