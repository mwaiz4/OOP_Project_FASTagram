#pragma once

#include "ui/views/PostCard.h"

class VideoPost;

// A video in a square frame. Its poster shows until it is clicked; then the
// shared player plays it here with sound, and clicks pause and resume it. A
// small button turns the sound off and on, and a thin bar shows the progress.
class VideoPostCard : public PostCard {
public:
    VideoPostCard(AppContext& ctx, ScreenManager& screens, VideoPost& post);
    void draw_tile(Rectangle tile) const override;

protected:
    float body_height(float width) const override;
    void update_body(Rectangle body, float seconds) override;
    void draw_body(Rectangle body) const override;

private:
    bool playing_here() const;

    VideoPost& video_;
    IconButton sound_;
};
