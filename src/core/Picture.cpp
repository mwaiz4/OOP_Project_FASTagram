#include "core/Picture.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <utility>

Picture::Picture()
    : width_(0), height_(0), pixels_(nullptr) {}

Picture::Picture(int width, int height)
    : width_(0), height_(0), pixels_(nullptr) {
    if (width <= 0 || height <= 0 || width > 8192 || height > 8192) {
        throw std::invalid_argument("Picture size is out of range");
    }
    width_ = width;
    height_ = height;
    pixels_ = new unsigned char[static_cast<std::size_t>(byte_size())]();
}

Picture::Picture(int width, int height, const unsigned char* rgba)
    : Picture(width, height) {
    if (rgba == nullptr) {
        throw std::invalid_argument("Picture data is missing");
    }
    std::memcpy(pixels_, rgba, static_cast<std::size_t>(byte_size()));
}

Picture::~Picture() {
    release();
}

Picture::Picture(const Picture& other)
    : width_(other.width_), height_(other.height_), pixels_(nullptr) {
    if (other.pixels_ != nullptr) {
        pixels_ = new unsigned char[static_cast<std::size_t>(other.byte_size())];
        std::memcpy(pixels_, other.pixels_, static_cast<std::size_t>(other.byte_size()));
    }
}

Picture& Picture::operator=(const Picture& other) {
    if (this != &other) {
        Picture copy(other);       // copy first: if new[] throws, *this is untouched
        *this = std::move(copy);
    }
    return *this;
}

Picture::Picture(Picture&& other) noexcept
    : width_(other.width_), height_(other.height_), pixels_(other.pixels_) {
    other.width_ = 0;
    other.height_ = 0;
    other.pixels_ = nullptr;
}

Picture& Picture::operator=(Picture&& other) noexcept {
    if (this != &other) {
        release();
        width_ = other.width_;
        height_ = other.height_;
        pixels_ = other.pixels_;
        other.width_ = 0;
        other.height_ = 0;
        other.pixels_ = nullptr;
    }
    return *this;
}

void Picture::release() {
    delete[] pixels_;
    pixels_ = nullptr;
    width_ = 0;
    height_ = 0;
}

int Picture::width() const { return width_; }
int Picture::height() const { return height_; }
bool Picture::empty() const { return pixels_ == nullptr; }
int Picture::byte_size() const { return width_ * height_ * kChannels; }
const unsigned char* Picture::data() const { return pixels_; }
unsigned char* Picture::data() { return pixels_; }

unsigned char* Picture::pixel(int x, int y) {
    return pixels_ + (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                      static_cast<std::size_t>(x)) * kChannels;
}

const unsigned char* Picture::pixel(int x, int y) const {
    return pixels_ + (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                      static_cast<std::size_t>(x)) * kChannels;
}

Picture Picture::cropped(int x, int y, int width, int height) const {
    if (empty() || x < 0 || y < 0 || width <= 0 || height <= 0 ||
        x + width > width_ || y + height > height_) {
        throw std::invalid_argument("Crop is outside the picture");
    }
    Picture result(width, height);
    for (int row = 0; row < height; ++row) {
        std::memcpy(result.pixel(0, row), pixel(x, y + row),
                    static_cast<std::size_t>(width) * kChannels);
    }
    return result;
}

Picture Picture::cropped_square(float offset) const {
    if (empty()) {
        throw std::invalid_argument("Cannot crop an empty picture");
    }
    offset = std::min(1.0f, std::max(0.0f, offset));
    const int side = std::min(width_, height_);
    const int x = width_ > side ? static_cast<int>(offset * static_cast<float>(width_ - side)) : 0;
    const int y = height_ > side ? static_cast<int>(offset * static_cast<float>(height_ - side)) : 0;
    return cropped(x, y, side, side);
}

Picture Picture::resized(int width, int height) const {
    if (empty()) {
        throw std::invalid_argument("Cannot resize an empty picture");
    }
    Picture result(width, height);
    // Each target pixel averages the block of source pixels it covers.
    for (int ty = 0; ty < height; ++ty) {
        const int sy0 = ty * height_ / height;
        const int sy1 = std::max(sy0 + 1, (ty + 1) * height_ / height);
        for (int tx = 0; tx < width; ++tx) {
            const int sx0 = tx * width_ / width;
            const int sx1 = std::max(sx0 + 1, (tx + 1) * width_ / width);
            unsigned long sum[kChannels] = {0, 0, 0, 0};
            unsigned long count = 0;
            for (int sy = sy0; sy < sy1; ++sy) {
                for (int sx = sx0; sx < sx1; ++sx) {
                    const unsigned char* p = pixel(sx, sy);
                    for (int c = 0; c < kChannels; ++c) {
                        sum[c] += p[c];
                    }
                    ++count;
                }
            }
            unsigned char* out = result.pixel(tx, ty);
            for (int c = 0; c < kChannels; ++c) {
                out[c] = static_cast<unsigned char>(sum[c] / count);
            }
        }
    }
    return result;
}

Picture Picture::limited_to(int max_side) const {
    if (empty() || (width_ <= max_side && height_ <= max_side)) {
        return *this;
    }
    const float scale = static_cast<float>(max_side) / static_cast<float>(std::max(width_, height_));
    const int w = std::max(1, static_cast<int>(static_cast<float>(width_) * scale));
    const int h = std::max(1, static_cast<int>(static_cast<float>(height_) * scale));
    return resized(w, h);
}

Picture Picture::circle_masked() const {
    Picture result(*this);
    const float cx = static_cast<float>(width_) / 2.0f;
    const float cy = static_cast<float>(height_) / 2.0f;
    const float radius = std::min(cx, cy);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const float dx = static_cast<float>(x) + 0.5f - cx;
            const float dy = static_cast<float>(y) + 0.5f - cy;
            if (dx * dx + dy * dy > radius * radius) {
                result.pixel(x, y)[3] = 0;
            }
        }
    }
    return result;
}
