#pragma once

#include "ui/widgets/Button.h"
#include "ui/views/PostCard.h"

class LostFoundPost;

// A lost or found item with its status (X4). The poster sees "Mark claimed".
class LostFoundPostCard : public PostCard {
public:
    LostFoundPostCard(AppContext& ctx, ScreenManager& screens, LostFoundPost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void update_body(Rectangle body, float seconds) override;
    void draw_body(Rectangle body) const override;

private:
    bool can_claim() const;

    LostFoundPost& item_;
    Button claim_;
};
