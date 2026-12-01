#include "models/BrightnessFilter.h"

#include "core/Picture.h"

BrightnessFilter::BrightnessFilter(float strength)
    : Filter(strength) {}

void BrightnessFilter::operator()(Picture& picture) const {
    const float shift = strength() * 128.0f;
    for (int y = 0; y < picture.height(); ++y) {
        for (int x = 0; x < picture.width(); ++x) {
            unsigned char* p = picture.pixel(x, y);
            for (int c = 0; c < 3; ++c) {
                p[c] = to_byte(p[c] + shift);
            }
        }
    }
}

Filter* BrightnessFilter::clone() const { return new BrightnessFilter(*this); }
std::string BrightnessFilter::name() const { return "Brightness"; }
