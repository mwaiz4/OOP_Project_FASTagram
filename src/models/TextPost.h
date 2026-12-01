#pragma once

#include "models/Post.h"

// A short message drawn on a card (P2). The caption is the message; it must
// not be empty and has its own, longer limit.
class TextPost : public Post {
public:
    static constexpr std::size_t kMaxText = 280;

    TextPost();
    TextPost(int author_id, const Time& created, const std::string& text, int group_id = 0);

    PostType type() const override;
    std::string kind_label() const override;

    void read(std::istream& in) override;

protected:
    void validate_caption(const std::string& caption) const override;
};
