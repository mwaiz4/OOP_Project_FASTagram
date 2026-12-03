#include "models/PhotoPost.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"

#include <stdexcept>

PhotoPost::PhotoPost() = default;

PhotoPost::PhotoPost(int author_id, const Time& created, const std::string& caption,
                     const std::string& image, int group_id)
    : Post(author_id, created, caption, group_id), image_(image) {
    if (image_.empty()) {
        throw ValidationError("A photo post needs a picture");
    }
    validate_caption(this->caption());
}

const std::string& PhotoPost::image() const { return image_; }
PostType PhotoPost::type() const { return PostType::Photo; }
std::string PhotoPost::kind_label() const { return "Photo"; }
Array<std::string> PhotoPost::image_names() const { return {image_}; }

void PhotoPost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::write_string(out, image_);
}

void PhotoPost::read(std::istream& in) {
    Post::read(in);
    image_ = BinaryIO::read_string(in);
    if (image_.empty()) {
        throw std::runtime_error("Damaged photo post: no picture");
    }
}
