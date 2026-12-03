#include "models/Post.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"
#include "models/Comment.h"

#include <algorithm>
#include <stdexcept>

int Post::next_id_ = 1;

Post::Post()
    : id_(0), author_id_(0), created_(0), group_id_(0) {}

Post::Post(int author_id, const Time& created, const std::string& caption, int group_id)
    : id_(0), author_id_(author_id), created_(created), caption_(TextParser::trim(caption)),
      group_id_(group_id) {
    if (author_id <= 0) {
        throw ValidationError("A post needs an author");
    }
    if (group_id < 0) {
        throw ValidationError("Invalid group");
    }
    id_ = next_id_++;
}

Post::~Post() {
    for (Comment* comment : comments_) {
        delete comment;
    }
}

void Post::set_next_id(int next_id) {
    if (next_id < 1) {
        throw std::invalid_argument("Next post ID must be positive");
    }
    next_id_ = next_id;
}

int Post::peek_next_id() { return next_id_; }

int Post::id() const { return id_; }
int Post::author_id() const { return author_id_; }
const Time& Post::created() const { return created_; }
const std::string& Post::caption() const { return caption_; }
int Post::group_id() const { return group_id_; }

void Post::set_caption(const std::string& caption) {
    const std::string clean = TextParser::trim(caption);
    validate_caption(clean);
    caption_ = clean;
}

void Post::validate_caption(const std::string& caption) const {
    if (caption.size() > kMaxCaption) {
        throw ValidationError("Caption can be at most 200 characters");
    }
}

Array<std::string> Post::tags() const { return TextParser::hashtags(search_text()); }
Array<std::string> Post::mentions() const { return TextParser::mentions(search_text()); }

void Post::add_comment(Comment* comment) {
    if (comment == nullptr) {
        throw std::invalid_argument("Comment is missing");
    }
    if (comment->post_id() != id_) {
        throw std::invalid_argument("Comment belongs to another post");
    }
    comments_.push_back(comment);
}

bool Post::remove_comment(int comment_id) {
    for (auto it = comments_.begin(); it != comments_.end(); ++it) {
        if ((*it)->id() == comment_id) {
            delete *it;
            comments_.erase(it);
            return true;
        }
    }
    for (Comment* comment : comments_) {
        if (comment->remove_reply(comment_id)) {
            return true;
        }
    }
    return false;
}

Comment* Post::find_comment(int comment_id) const {
    for (Comment* comment : comments_) {
        if (Comment* found = comment->find(comment_id)) {
            return found;
        }
    }
    return nullptr;
}

const Array<Comment*>& Post::comments() const { return comments_; }

int Post::comment_count() const {
    int total = 0;
    for (const Comment* comment : comments_) {
        total += comment->thread_size();
    }
    return total;
}

void Post::forget_user(int user_id) {
    remove_like(user_id);
    for (auto it = comments_.begin(); it != comments_.end();) {
        if ((*it)->author_id() == user_id) {
            delete *it;
            it = comments_.erase(it);
        } else {
            (*it)->forget_user(user_id);
            ++it;
        }
    }
}

std::string Post::search_text() const { return caption_; }
Array<std::string> Post::image_names() const { return {}; }
bool Post::is_pinned() const { return false; }

void Post::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_i32(out, author_id_);
    created_.write(out);
    BinaryIO::write_string(out, caption_);
    BinaryIO::write_i32(out, group_id_);
    write_likes(out);
}

void Post::read(std::istream& in) {
    id_ = BinaryIO::read_i32(in);
    author_id_ = BinaryIO::read_i32(in);
    created_.read(in);
    caption_ = BinaryIO::read_string(in);
    group_id_ = BinaryIO::read_i32(in);
    read_likes(in);
    if (id_ <= 0 || author_id_ <= 0 || group_id_ < 0) {
        throw std::runtime_error("Damaged post record");
    }
}

bool operator<(const Post& lhs, const Post& rhs) noexcept {
    if (lhs.created_ != rhs.created_) {
        return lhs.created_ < rhs.created_;
    }
    return lhs.id_ < rhs.id_;
}
