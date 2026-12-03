#pragma once

#include "ui/views/PostCard.h"

#include "core/Array.h"

class PollPost;

// A question with live counts (P4). Clicking an option submits a vote; the
// poll itself decides whether the vote counts.
class PollPostCard : public PostCard {
public:
    PollPostCard(AppContext& ctx, ScreenManager& screens, PollPost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void update_body(Rectangle body, float seconds) override;
    void draw_body(Rectangle body) const override;
    bool shows_caption() const override;

private:
    Rectangle option_rect(Rectangle body, std::size_t index) const;
    float question_height(float width) const;

    PollPost& poll_;
    int hovered_;
};
