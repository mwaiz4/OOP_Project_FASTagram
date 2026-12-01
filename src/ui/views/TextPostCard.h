#pragma once

#include "ui/views/PostCard.h"

class TextPost;

// A short message drawn large on a coloured card (P2).
class TextPostCard : public PostCard {
public:
    TextPostCard(AppContext& ctx, ScreenManager& screens, TextPost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void update_body(Rectangle body, float seconds) override;
    void draw_body(Rectangle body) const override;
    bool shows_caption() const override;

private:
    mutable LinkText text_;
};
