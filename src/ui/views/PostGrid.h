#pragma once

#include "raylib.h"

#include "core/Array.h"

class Post;
class PostCard;
class ScreenManager;
class ScrollView;
struct AppContext;

// A three-column grid of posts (F2, R1). Each tile is drawn by the post's
// own card through the same polymorphic call the feed uses, so the grid is
// not a second drawing path.
class PostGrid {
public:
    PostGrid(AppContext& ctx, ScreenManager& screens);
    ~PostGrid();

    PostGrid(const PostGrid&) = delete;
    PostGrid& operator=(const PostGrid&) = delete;

    void set_posts(const Array<Post*>& posts);
    bool empty() const;

    // Returns the height used. A clicked tile opens its post.
    float update(float x, float y, float width, const ScrollView& view);
    void draw(const ScrollView& view) const;

private:
    AppContext& ctx_;
    ScreenManager& screens_;
    Array<PostCard*> cards_;  // owned
    Array<Post*> posts_;
    Array<int> ids_;          // compared too: a freed address can be reused
    Array<Rectangle> tiles_;
    int hovered_;
};
