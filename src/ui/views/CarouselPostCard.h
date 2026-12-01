#pragma once

#include "ui/views/PostCard.h"

class CarouselPost;

// Up to five pictures with arrows and position dots (P3). The card pages
// through them with the post's own operator[].
class CarouselPostCard : public PostCard {
public:
    CarouselPostCard(AppContext& ctx, ScreenManager& screens, CarouselPost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void update_body(Rectangle body, float seconds) override;
    void draw_body(Rectangle body) const override;
    bool double_click_likes() const override;

private:
    CarouselPost& carousel_;
    std::size_t index_;
    IconButton previous_;
    IconButton next_;
};
