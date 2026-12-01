#include "ui/views/PhotoPostCard.h"

#include "core/Theme.h"
#include "models/PhotoPost.h"
#include "services/AppContext.h"
#include "ui/Paint.h"

PhotoPostCard::PhotoPostCard(AppContext& ctx, ScreenManager& screens, PhotoPost& post)
    : PostCard(ctx, screens, post), photo_(post) {}

float PhotoPostCard::body_height(float width) const { return width; }
bool PhotoPostCard::double_click_likes() const { return true; }

void PhotoPostCard::draw_body(Rectangle body) const {
    Paint::picture(ctx_.images, photo_.image(), body);
    if (pop_ > 0.0f) {
        const float size = 90.0f + (0.35f - pop_) * 120.0f;
        Icons::draw(Icon::Heart, Vector2{body.x + body.width / 2.0f, body.y + body.height / 2.0f}, size,
                    Fade(WHITE, pop_ / 0.35f), true);
    }
}

void PhotoPostCard::draw_tile(Rectangle tile) const {
    Paint::picture(ctx_.images, photo_.image(), tile);
}
