#pragma once

#include "raylib.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/LinkText.h"

class Post;
class ScreenManager;
struct AppContext;

// The view of one post (section 4, "Where drawing code lives"). The card
// draws the parts every post shares (author, time, like and comment row,
// caption with links) and leaves the body to the derived card of each kind.
// Feeds and grids hold cards through this base and call the same draw, so
// they never check which kind of post they show (F1, F2).
class PostCard {
public:
    // Factory: the one place that picks the view class for a post. Feeds
    // hold the result through this base and never look at the kind again.
    // Caller owns the result.
    static PostCard* create(AppContext& ctx, ScreenManager& screens, Post& post);

    PostCard(AppContext& ctx, ScreenManager& screens, Post& post);
    virtual ~PostCard();

    PostCard(const PostCard&) = delete;
    PostCard& operator=(const PostCard&) = delete;

    int post_id() const;
    Post& post() const;

    float height(float width);               // the full card for this width
    void update(Rectangle area, float seconds);
    void draw(Rectangle area) const;
    virtual void draw_tile(Rectangle tile) const = 0;  // square grid tile

    void set_in_detail(bool in_detail);      // comment icon does not navigate

protected:
    static constexpr float kHeader = 58.0f;
    static constexpr float kActions = 44.0f;

    virtual float body_height(float width) const = 0;
    virtual void update_body(Rectangle body, float seconds);
    virtual void draw_body(Rectangle body) const = 0;
    virtual bool shows_caption() const;
    virtual bool double_click_likes() const;

    void like();
    void open_menu();
    void draw_tile_label(Rectangle tile, const std::string& text) const;

    AppContext& ctx_;
    ScreenManager& screens_;
    Post& post_;
    LinkText caption_;
    float pop_;  // heart pop animation, seconds left

private:
    void handle_link(const LinkText& text);
    Rectangle header_rect(Rectangle area) const;
    Rectangle body_rect(Rectangle area) const;

    Avatar avatar_;
    IconButton like_button_;
    IconButton comment_button_;
    IconButton menu_button_;
    IconButton save_button_;  // the bookmark (P8)
    Rectangle name_rect_;
    float last_width_;
    bool in_detail_;
};
