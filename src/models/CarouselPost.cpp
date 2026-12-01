#include "models/CarouselPost.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"

#include <stdexcept>

CarouselPost::CarouselPost() = default;

CarouselPost::CarouselPost(int author_id, const Time& created, const std::string& caption,
                           const std::vector<std::string>& images, int group_id)
    : Post(author_id, created, caption, group_id) {
    validate_images(images);
    images_ = images;
    validate_caption(this->caption());
}

void CarouselPost::validate_images(const std::vector<std::string>& images) {
    if (images.empty()) {
        throw ValidationError("A carousel needs at least one picture");
    }
    if (images.size() > kMaxImages) {
        throw ValidationError("A carousel can hold at most 5 pictures");
    }
    for (const std::string& image : images) {
        if (image.empty()) {
            throw ValidationError("A carousel picture is missing");
        }
    }
}

std::size_t CarouselPost::count() const { return images_.size(); }

const std::string& CarouselPost::operator[](std::size_t index) const {
    if (index >= images_.size()) {
        throw std::out_of_range("Carousel has no picture " + std::to_string(index));
    }
    return images_[index];
}

PostType CarouselPost::type() const { return PostType::Carousel; }
std::string CarouselPost::kind_label() const { return "Carousel"; }
std::vector<std::string> CarouselPost::image_names() const { return images_; }

void CarouselPost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(images_.size()));
    for (const std::string& image : images_) {
        BinaryIO::write_string(out, image);
    }
}

void CarouselPost::read(std::istream& in) {
    Post::read(in);
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count == 0 || count > kMaxImages) {
        throw std::runtime_error("Damaged carousel record");
    }
    std::vector<std::string> images;
    for (std::uint32_t i = 0; i < count; ++i) {
        images.push_back(BinaryIO::read_string(in));
    }
    validate_images(images);
    images_ = images;
}
