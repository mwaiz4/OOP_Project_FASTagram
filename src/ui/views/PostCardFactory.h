#pragma once

class Post;
class PostCard;
class ScreenManager;
struct AppContext;

// The one place that picks the view class for a post. Feeds hold the result
// through the PostCard base and never look at the kind again.
class PostCardFactory {
public:
    PostCardFactory() = delete;
    static PostCard* create(AppContext& ctx, ScreenManager& screens, Post& post);  // caller owns it
};
