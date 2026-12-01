#include "ui/widgets/Widget.h"

#include "ui/Input.h"

Widget::Widget()
    : bounds_{0.0f, 0.0f, 0.0f, 0.0f}, visible_(true), enabled_(true), hovered_(false),
      hover_time_(0.0f) {}

Widget::~Widget() = default;

void Widget::set_bounds(Rectangle bounds) { bounds_ = bounds; }
Rectangle Widget::bounds() const { return bounds_; }
void Widget::set_visible(bool visible) { visible_ = visible; }
bool Widget::visible() const { return visible_; }
void Widget::set_enabled(bool enabled) { enabled_ = enabled; }
bool Widget::enabled() const { return enabled_; }
void Widget::set_tooltip(const std::string& tooltip) { tooltip_ = tooltip; }
bool Widget::hovered() const { return hovered_; }

bool Widget::hit_test(Vector2 point) const {
    return CheckCollisionPointRec(point, bounds_);
}

int Widget::hover_cursor() const { return MOUSE_CURSOR_POINTING_HAND; }

void Widget::update(float seconds) {
    if (!visible_) {
        hovered_ = false;
        hover_time_ = 0.0f;
        return;
    }
    Input::note_widget(bounds_);
    hovered_ = Input::hover(bounds_) && hit_test(Input::mouse());
    if (!hovered_) {
        hover_time_ = 0.0f;
        return;
    }
    if (enabled_) {
        Input::request_cursor(hover_cursor());
    }
    hover_time_ += seconds;
    if (!tooltip_.empty() && hover_time_ > 0.5f) {
        Input::show_tooltip(tooltip_, Vector2{bounds_.x + bounds_.width / 2.0f, bounds_.y});
    }
}
