#include "models/TextPost.h"

#include "core/ValidationError.h"

TextPost::TextPost() = default;

TextPost::TextPost(int author_id, const Time& created, const std::string& text, int group_id)
    : Post(author_id, created, text, group_id) {
    validate_caption(caption());
}

PostType TextPost::type() const { return PostType::Text; }
std::string TextPost::kind_label() const { return "Text"; }

void TextPost::validate_caption(const std::string& caption) const {
    if (caption.empty()) {
        throw ValidationError("A text post cannot be empty");
    }
    if (caption.size() > kMaxText) {
        throw ValidationError("A text post can be at most 280 characters");
    }
}

void TextPost::read(std::istream& in) {
    Post::read(in);
    validate_caption(caption());
}
