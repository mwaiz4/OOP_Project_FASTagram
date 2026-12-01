#pragma once

#include "models/Post.h"

#include <cstdint>
#include <string>
#include <vector>

class Account;
class Post;
class Time;

// Everything the New post screen collects before publishing (C1). The screen
// fills a draft; PostFactory alone decides which class it becomes.
struct PostDraft {
    PostType type = PostType::Photo;
    std::string caption;               // caption, text body, poll question or notice body
    std::vector<std::string> images;   // photo uses images[0]; carousel uses all
    std::vector<std::string> options;  // poll options
    std::string title;                 // notice title
    std::string item;                  // lost & found
    std::string place;
    bool found = false;
    int group_id = 0;                  // study group, 0 = public
};

// The one place that decides which class a post is (C1, D1). No screen
// constructs posts directly, so adding a post kind never touches the screens.
class PostFactory {
public:
    PostFactory() = delete;

    // An empty post of the kind named by a posts.dat type tag, ready for
    // read(). Throws std::runtime_error on an unknown tag.
    static Post* create(std::uint8_t type_tag);

    // A new post from the New post screen. Throws ValidationError for bad
    // input and PermissionError when the author may not publish this kind.
    static Post* create(const PostDraft& draft, const Account& author, const Time& now);
};
