#pragma once

#include "core/Array.h"

#include "models/Post.h"

// A square picture with a caption (P1): the first concrete kind of post.
class PhotoPost : public Post {
public:
    PhotoPost();
    PhotoPost(int author_id, const Time& created, const std::string& caption,
              const std::string& image, int group_id = 0);

    const std::string& image() const;

    PostType type() const override;
    std::string kind_label() const override;
    Array<std::string> image_names() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string image_;  // name inside the ImageStore, e.g. "posts/p_12.png"
};
