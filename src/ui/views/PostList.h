#pragma once

#include "raylib.h"

#include <vector>

class Post;
class PostCard;
class ScreenManager;
class ScrollView;
struct AppContext;

// A column of post cards inside a scroll view, reused by the home feed, tag
// page, campus board, society page and group feed. It owns its cards and
// keeps them while the list of posts stays the same, so a carousel keeps its
// page and the like animation keeps playing.
class PostList {
public:
    PostList(AppContext& ctx, ScreenManager& screens);
    ~PostList();

    PostList(const PostList&) = delete;
    PostList& operator=(const PostList&) = delete;

    void set_posts(const std::vector<Post*>& posts);
    void clear();
    bool empty() const;
    std::size_t size() const;
    const PostCard& card(std::size_t index) const;
    Rectangle rect(std::size_t index) const;

    // Lays the cards out from y, updates the visible ones; returns the height.
    float update(float x, float y, float width, const ScrollView& view, float seconds);
    void draw(const ScrollView& view) const;

private:
    AppContext& ctx_;
    ScreenManager& screens_;
    std::vector<PostCard*> cards_;  // owned
    std::vector<Post*> posts_;      // not owned; what the cards were built from
    std::vector<int> ids_;          // compared too: a freed address can be reused
    std::vector<Rectangle> rects_;
};
