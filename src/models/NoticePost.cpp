#include "models/NoticePost.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

NoticePost::NoticePost() = default;

NoticePost::NoticePost(int author_id, const Time& created, const std::string& title,
                       const std::string& body)
    : Post(author_id, created, body), title_(checked_title(title)) {
    validate_caption(caption());
}

std::string NoticePost::checked_title(const std::string& title) {
    const std::string clean = TextParser::trim(title);
    if (clean.empty()) {
        throw ValidationError("A notice needs a title");
    }
    if (clean.size() > kMaxTitle) {
        throw ValidationError("A notice title can be at most 80 characters");
    }
    return clean;
}

const std::string& NoticePost::title() const { return title_; }
PostType NoticePost::type() const { return PostType::Notice; }
std::string NoticePost::kind_label() const { return "Notice"; }
std::string NoticePost::search_text() const { return title_ + ' ' + caption(); }
bool NoticePost::is_pinned() const { return true; }

void NoticePost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::write_string(out, title_);
}

void NoticePost::read(std::istream& in) {
    Post::read(in);
    title_ = checked_title(BinaryIO::read_string(in));
}
