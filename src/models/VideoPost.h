#pragma once

#include "core/Array.h"
#include "models/Post.h"

#include <string>

// A video with a caption. The post keeps the names of two files in the
// ImageStore: the video itself (copied into the app's folder when it was
// shared) and a still "poster" picture, shown in grids and before it plays.
class VideoPost : public Post {
public:
    static constexpr int kMaxSeconds = 300;  // five minutes

    VideoPost();
    VideoPost(int author_id, const Time& created, const std::string& caption, const std::string& video,
              const std::string& poster, int milliseconds, int group_id = 0);

    const std::string& video() const;
    const std::string& poster() const;
    int milliseconds() const;
    std::string length_label() const;  // "0:42"

    PostType type() const override;
    std::string kind_label() const override;
    Array<std::string> image_names() const override;  // poster and video: both are deleted with the post

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    void check() const;

    std::string video_;   // e.g. "posts/v_1764_1.mp4"
    std::string poster_;  // e.g. "posts/v_1764_1.png"
    int milliseconds_ = 0;
};
