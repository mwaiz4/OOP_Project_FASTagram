#include "ui/Input.h"
#include "core/Array.h"

#include <cmath>

Vector2 Input::mouse_{0.0f, 0.0f};
bool Input::press_ = false;
bool Input::press_consumed_ = false;
bool Input::double_press_ = false;
bool Input::right_press_ = false;
float Input::wheel_ = 0.0f;
bool Input::blocked_ = false;
int Input::cursor_ = MOUSE_CURSOR_DEFAULT;
double Input::last_press_time_ = -10.0;
Vector2 Input::last_press_pos_{0.0f, 0.0f};
Array<Rectangle> Input::clips_;
std::string Input::tooltip_;
Vector2 Input::tooltip_pos_{0.0f, 0.0f};
Array<Rectangle> Input::widget_bounds_;

void Input::begin_frame(float) {
    mouse_ = GetMousePosition();
    press_ = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    right_press_ = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    press_consumed_ = false;
    double_press_ = false;
    if (press_) {
        const double now = GetTime();
        const float dx = mouse_.x - last_press_pos_.x;
        const float dy = mouse_.y - last_press_pos_.y;
        double_press_ = now - last_press_time_ < 0.35 && std::sqrt(dx * dx + dy * dy) < 12.0f;
        last_press_time_ = double_press_ ? -10.0 : now;
        last_press_pos_ = mouse_;
    }
    wheel_ = GetMouseWheelMove();
    blocked_ = false;
    cursor_ = MOUSE_CURSOR_DEFAULT;
    clips_.clear();
    tooltip_.clear();
    widget_bounds_.clear();
}

void Input::end_frame() {
    static int applied = -1;
    if (cursor_ != applied) {
        SetMouseCursor(cursor_);
        applied = cursor_;
    }
}

Vector2 Input::mouse() { return mouse_; }

bool Input::inside_clip(Vector2 point) {
    return clips_.empty() || CheckCollisionPointRec(point, clips_.back());
}

bool Input::hover(Rectangle area) {
    return !blocked_ && CheckCollisionPointRec(mouse_, area) && inside_clip(mouse_);
}

bool Input::clicked(Rectangle area) {
    if (press_ && !press_consumed_ && hover(area)) {
        press_consumed_ = true;
        return true;
    }
    return false;
}

bool Input::double_clicked(Rectangle area) {
    if (double_press_ && !press_consumed_ && hover(area)) {
        press_consumed_ = true;
        return true;
    }
    return false;
}

bool Input::right_clicked(Rectangle area) {
    if (right_press_ && hover(area)) {
        right_press_ = false;
        return true;
    }
    return false;
}

bool Input::pressed_anywhere() { return press_; }
bool Input::mouse_down() { return IsMouseButtonDown(MOUSE_BUTTON_LEFT); }
void Input::consume_click() { press_consumed_ = true; }

float Input::wheel() { return blocked_ ? 0.0f : wheel_; }
void Input::consume_wheel() { wheel_ = 0.0f; }

void Input::push_clip(Rectangle area) {
    if (!clips_.empty()) {
        // Nested clips: keep only the overlapping part.
        const Rectangle outer = clips_.back();
        const float x1 = std::fmax(area.x, outer.x);
        const float y1 = std::fmax(area.y, outer.y);
        const float x2 = std::fmin(area.x + area.width, outer.x + outer.width);
        const float y2 = std::fmin(area.y + area.height, outer.y + outer.height);
        area = Rectangle{x1, y1, std::fmax(0.0f, x2 - x1), std::fmax(0.0f, y2 - y1)};
    }
    clips_.push_back(area);
}

void Input::pop_clip() {
    if (!clips_.empty()) {
        clips_.pop_back();
    }
}

void Input::set_blocked(bool blocked) { blocked_ = blocked; }
bool Input::blocked() { return blocked_; }

void Input::request_cursor(int cursor) {
    if (!blocked_) {
        cursor_ = cursor;
    }
}

void Input::show_tooltip(const std::string& text, Vector2 at) {
    tooltip_ = text;
    tooltip_pos_ = at;
}

const std::string& Input::tooltip() { return tooltip_; }
Vector2 Input::tooltip_position() { return tooltip_pos_; }

void Input::note_widget(Rectangle bounds) { widget_bounds_.push_back(bounds); }
const Array<Rectangle>& Input::widget_bounds() { return widget_bounds_; }
