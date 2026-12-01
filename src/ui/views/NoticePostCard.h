#pragma once

#include "ui/views/PostCard.h"

class NoticePost;

// An official notice with a title, pinned above the feeds (X2).
class NoticePostCard : public PostCard {
public:
    NoticePostCard(AppContext& ctx, ScreenManager& screens, NoticePost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void draw_body(Rectangle body) const override;
    bool shows_caption() const override;

private:
    NoticePost& notice_;
};
