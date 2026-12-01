#pragma once

#include "models/Post.h"

#include <string>
#include <vector>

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
