#pragma once

#include "models/PostDraft.h"

#include <cstdint>

class Account;
class Post;
class Time;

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
