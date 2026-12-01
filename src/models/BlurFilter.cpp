#include "models/BlurFilter.h"

#include "core/Picture.h"

#include <algorithm>
#include <vector>

BlurFilter::BlurFilter(float strength)
    : Filter(strength) {}

int BlurFilter::radius() const {
    return static_cast<int>(std::max(0.0f, strength()) * 8.0f + 0.5f);
}

void BlurFilter::operator()(Picture& picture) const {
    const int r = radius();
    if (r == 0 || picture.empty()) {
        return;
    }
    const int w = picture.width();
    const int h = picture.height();
    std::vector<unsigned char> temp(static_cast<std::size_t>(picture.byte_size()));

    // Horizontal pass into temp, then vertical pass back into the picture.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int sum[4] = {0, 0, 0, 0};
            int count = 0;
            for (int dx = -r; dx <= r; ++dx) {
                const int sx = std::min(w - 1, std::max(0, x + dx));
                const unsigned char* p = picture.pixel(sx, y);
                for (int c = 0; c < 4; ++c) {
                    sum[c] += p[c];
                }
                ++count;
            }
            unsigned char* out = &temp[(static_cast<std::size_t>(y) * w + x) * 4];
            for (int c = 0; c < 4; ++c) {
                out[c] = static_cast<unsigned char>(sum[c] / count);
            }
        }
    }
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int sum[4] = {0, 0, 0, 0};
            int count = 0;
            for (int dy = -r; dy <= r; ++dy) {
                const int sy = std::min(h - 1, std::max(0, y + dy));
                const unsigned char* p = &temp[(static_cast<std::size_t>(sy) * w + x) * 4];
                for (int c = 0; c < 4; ++c) {
                    sum[c] += p[c];
                }
                ++count;
            }
            unsigned char* out = picture.pixel(x, y);
            for (int c = 0; c < 4; ++c) {
                out[c] = static_cast<unsigned char>(sum[c] / count);
            }
        }
    }
}

Filter* BlurFilter::clone() const { return new BlurFilter(*this); }
std::string BlurFilter::name() const { return "Blur"; }
