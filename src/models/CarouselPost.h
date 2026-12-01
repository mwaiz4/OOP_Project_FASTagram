#pragma once

#include "models/Post.h"

// Up to five pictures paged with arrows (P3). The post owns its image list,
// counts it itself and pages through it with operator[]; no screen reaches
// into a raw vector.
class CarouselPost : public Post {
public:
    static constexpr std::size_t kMaxImages = 5;

    CarouselPost();
    CarouselPost(int author_id, const Time& created, const std::string& caption,
                 const std::vector<std::string>& images, int group_id = 0);

    std::size_t count() const;
    // Throws std::out_of_range for a bad index.
    const std::string& operator[](std::size_t index) const;

    PostType type() const override;
    std::string kind_label() const override;
    std::vector<std::string> image_names() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    static void validate_images(const std::vector<std::string>& images);
    std::vector<std::string> images_;
};
