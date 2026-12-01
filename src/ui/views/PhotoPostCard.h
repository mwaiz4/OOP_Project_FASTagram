#pragma once

#include "ui/views/PostCard.h"

class PhotoPost;

// A square picture; a double-click on it likes the post (I1).
class PhotoPostCard : public PostCard {
public:
    PhotoPostCard(AppContext& ctx, ScreenManager& screens, PhotoPost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void draw_body(Rectangle body) const override;
    bool double_click_likes() const override;

private:
    PhotoPost& photo_;
};
