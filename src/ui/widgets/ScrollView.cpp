#include "ui/widgets/ScrollView.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Paint.h"

#include <algorithm>
#include <cmath>

ScrollView::ScrollView()
    : content_height_(0.0f), offset_(0.0f), velocity_(0.0f) {}

void ScrollView::set_content_height(float height) {
    content_height_ = height;
    clamp();
}

float ScrollView::content_top() const { return bounds_.y - offset_; }
float ScrollView::offset() const { return offset_; }
void ScrollView::scroll_to_top() { offset_ = 0.0f; velocity_ = 0.0f; }

void ScrollView::scroll_to_bottom() {
    offset_ = std::max(0.0f, content_height_ - bounds_.height);
    velocity_ = 0.0f;
}

bool ScrollView::at_bottom() const {
    return offset_ >= content_height_ - bounds_.height - 4.0f;
}

void ScrollView::clamp() {
    const float max_offset = std::max(0.0f, content_height_ - bounds_.height);
    offset_ = std::min(max_offset, std::max(0.0f, offset_));
}

void ScrollView::begin_input() const { Input::push_clip(bounds_); }
void ScrollView::end_input() const { Input::pop_clip(); }

void ScrollView::begin_draw() const {
    BeginScissorMode(static_cast<int>(bounds_.x), static_cast<int>(bounds_.y),
                     static_cast<int>(bounds_.width), static_cast<int>(bounds_.height));
}

void ScrollView::end_draw() const { EndScissorMode(); }

bool ScrollView::is_visible(float y, float height) const {
    return y + height >= bounds_.y && y <= bounds_.y + bounds_.height;
}

int ScrollView::hover_cursor() const { return MOUSE_CURSOR_DEFAULT; }

void ScrollView::update(float seconds) {
    Widget::update(seconds);
    if (hovered_) {
        const float wheel = Input::wheel();
        if (wheel != 0.0f) {
            velocity_ -= wheel * 900.0f;
            Input::consume_wheel();
        }
    }
    if (IsKeyPressed(KEY_PAGE_DOWN)) offset_ += bounds_.height * 0.8f;
    if (IsKeyPressed(KEY_PAGE_UP)) offset_ -= bounds_.height * 0.8f;
    if (IsKeyPressed(KEY_HOME) && IsKeyDown(KEY_LEFT_CONTROL)) offset_ = 0.0f;
    offset_ += velocity_ * seconds;
    velocity_ *= std::pow(0.0008f, seconds);  // smooth glide that settles quickly
    if (std::fabs(velocity_) < 5.0f) {
        velocity_ = 0.0f;
    }
    clamp();
}

void ScrollView::draw() const {
    if (content_height_ <= bounds_.height) {
        return;
    }
    const float ratio = bounds_.height / content_height_;
    const float bar_height = std::max(30.0f, bounds_.height * ratio);
    const float travel = bounds_.height - bar_height;
    const float position = offset_ / (content_height_ - bounds_.height);
    const Rectangle bar{bounds_.x + bounds_.width - 6.0f, bounds_.y + travel * position, 4.0f, bar_height};
    Paint::panel(bar, Fade(Theme::get().text_muted, 0.45f), 2.0f);
}
