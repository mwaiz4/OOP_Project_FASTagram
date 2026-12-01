#include "models/GrayscaleFilter.h"

#include "core/Picture.h"

#include <algorithm>

GrayscaleFilter::GrayscaleFilter(float strength)
    : Filter(strength) {}

void GrayscaleFilter::operator()(Picture& picture) const {
    const float amount = std::max(0.0f, strength());
    for (int y = 0; y < picture.height(); ++y) {
        for (int x = 0; x < picture.width(); ++x) {
            unsigned char* p = picture.pixel(x, y);
            const float grey = 0.299f * p[0] + 0.587f * p[1] + 0.114f * p[2];
            for (int c = 0; c < 3; ++c) {
                p[c] = to_byte(p[c] + (grey - p[c]) * amount);
            }
        }
    }
}

Filter* GrayscaleFilter::clone() const { return new GrayscaleFilter(*this); }
std::string GrayscaleFilter::name() const { return "Grayscale"; }
