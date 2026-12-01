#include "ui/views/CarouselPostCard.h"

#include "core/Theme.h"
#include "models/CarouselPost.h"
#include "services/AppContext.h"
#include "ui/Paint.h"

CarouselPostCard::CarouselPostCard(AppContext& ctx, ScreenManager& screens, CarouselPost& post)
    : PostCard(ctx, screens, post), carousel_(post), index_(0),
      previous_(Icon::ChevronLeft, "Previous"), next_(Icon::ChevronRight, "Next") {
    previous_.set_color(WHITE);
    next_.set_color(WHITE);
}

float CarouselPostCard::body_height(float width) const { return width; }
bool CarouselPostCard::double_click_likes() const { return true; }

void CarouselPostCard::update_body(Rectangle body, float seconds) {
    if (index_ >= carousel_.count()) {
        index_ = 0;
    }
    const float y = body.y + body.height / 2.0f - 20.0f;
    previous_.set_bounds(Rectangle{body.x + 8.0f, y, 40.0f, 40.0f});
    next_.set_bounds(Rectangle{body.x + body.width - 48.0f, y, 40.0f, 40.0f});
    previous_.set_visible(index_ > 0);
    next_.set_visible(index_ + 1 < carousel_.count());
    previous_.update(seconds);
    next_.update(seconds);
    if (previous_.clicked() && index_ > 0) --index_;
    if (next_.clicked() && index_ + 1 < carousel_.count()) ++index_;
}

void CarouselPostCard::draw_body(Rectangle body) const {
    Paint::picture(ctx_.images, carousel_[index_], body);
    for (const IconButton* arrow : {&previous_, &next_}) {
        if (arrow->visible()) {
            const Rectangle b = arrow->bounds();
            DrawCircleV(Vector2{b.x + 20.0f, b.y + 20.0f}, 18.0f, Fade(BLACK, 0.35f));
            arrow->draw();
        }
    }
    // Position dots and a "2/5" label.
    const float count = static_cast<float>(carousel_.count());
    const float start = body.x + body.width / 2.0f - (count - 1.0f) * 7.0f;
    for (std::size_t i = 0; i < carousel_.count(); ++i) {
        DrawCircleV(Vector2{start + static_cast<float>(i) * 14.0f, body.y + body.height - 16.0f}, 4.0f,
                    i == index_ ? WHITE : Fade(WHITE, 0.45f));
    }
    Paint::pill(std::to_string(index_ + 1) + "/" + std::to_string(carousel_.count()),
                body.x + body.width - 56.0f, body.y + 12.0f, 12.0f, Fade(BLACK, 0.5f), WHITE);
    if (pop_ > 0.0f) {
        Icons::draw(Icon::Heart, Vector2{body.x + body.width / 2.0f, body.y + body.height / 2.0f},
                    90.0f + (0.35f - pop_) * 120.0f, Fade(WHITE, pop_ / 0.35f), true);
    }
}

void CarouselPostCard::draw_tile(Rectangle tile) const {
    Paint::picture(ctx_.images, carousel_[0], tile);
    // Two stacked squares mark a carousel.
    const Rectangle mark{tile.x + tile.width - 22.0f, tile.y + 8.0f, 12.0f, 12.0f};
    DrawRectangleLinesEx(mark, 2.0f, WHITE);
    DrawRectangleLinesEx(Rectangle{mark.x - 4.0f, mark.y + 4.0f, 12.0f, 12.0f}, 2.0f, WHITE);
}
