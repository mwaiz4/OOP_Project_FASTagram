#pragma once

#include "ui/widgets/Widget.h"

// A scrolling viewport. The screen tells it how tall its content is; the
// view tracks the offset, clips drawing and input to the viewport, and draws
// a scroll bar. Content is laid out at content_top() and moves with it.
class ScrollView : public Widget {
public:
    ScrollView();

    void set_content_height(float height);
    float content_top() const;   // y of the content's first pixel on screen
    float offset() const;
    void scroll_to_top();
    void scroll_to_bottom();
    bool at_bottom() const;

    // Clip input to the viewport while updating the content...
    void begin_input() const;
    void end_input() const;
    // ...and clip drawing while drawing it.
    void begin_draw() const;
    void end_draw() const;

    bool is_visible(float y, float height) const;  // a content row is on screen

    void update(float seconds) override;
    void draw() const override;  // the scroll bar

protected:
    int hover_cursor() const override;

private:
    void clamp();

    float content_height_;
    float offset_;
    float velocity_;
};
