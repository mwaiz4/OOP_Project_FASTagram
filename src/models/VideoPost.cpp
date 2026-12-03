#include "models/VideoPost.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"

#include <stdexcept>

VideoPost::VideoPost() = default;

VideoPost::VideoPost(int author_id, const Time& created, const std::string& caption, const std::string& video,
                     const std::string& poster, int milliseconds, int group_id)
    : Post(author_id, created, caption, group_id), video_(video), poster_(poster), milliseconds_(milliseconds) {
    check();
    validate_caption(this->caption());
}

void VideoPost::check() const {
    if (video_.empty() || poster_.empty()) {
        throw ValidationError("A video post needs a video");
    }
    if (milliseconds_ <= 0) {
        throw ValidationError("This video has no length");
    }
    if (milliseconds_ > kMaxSeconds * 1000) {
        throw ValidationError("Videos can be at most 5 minutes long");
    }
}

const std::string& VideoPost::video() const { return video_; }
const std::string& VideoPost::poster() const { return poster_; }
int VideoPost::milliseconds() const { return milliseconds_; }

std::string VideoPost::length_label() const {
    const int seconds = (milliseconds_ + 500) / 1000;
    const int rest = seconds % 60;
    return std::to_string(seconds / 60) + ":" + (rest < 10 ? "0" : "") + std::to_string(rest);
}

PostType VideoPost::type() const { return PostType::Video; }
std::string VideoPost::kind_label() const { return "Video"; }
Array<std::string> VideoPost::image_names() const { return {poster_, video_}; }

void VideoPost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::write_string(out, video_);
    BinaryIO::write_string(out, poster_);
    BinaryIO::write_i32(out, milliseconds_);
}

void VideoPost::read(std::istream& in) {
    Post::read(in);
    video_ = BinaryIO::read_string(in);
    poster_ = BinaryIO::read_string(in);
    milliseconds_ = BinaryIO::read_i32(in);
    if (video_.empty() || poster_.empty() || milliseconds_ <= 0) {
        throw std::runtime_error("Damaged video post");
    }
}
