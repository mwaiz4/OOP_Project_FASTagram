#pragma once

#include "core/Array.h"
#include "models/Post.h"

#include <string>

// Everything the New post screen collects before publishing (C1). The screen
// fills a draft; PostFactory alone decides which class it becomes.
struct PostDraft {
    PostType type = PostType::Photo;
    std::string caption;               // caption, text body, poll question or notice body
    Array<std::string> images;   // photo uses images[0]; carousel uses all; video: images[0] is the poster
    Array<std::string> options;  // poll options
    std::string video;                 // video post: the copied video file
    int milliseconds = 0;              // its length
    std::string title;                 // notice title
    std::string item;                  // lost & found
    std::string place;
    bool found = false;
    int group_id = 0;                  // study group, 0 = public
};
