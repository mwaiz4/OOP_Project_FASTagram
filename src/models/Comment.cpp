#include "models/Comment.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

#include <algorithm>
#include <stdexcept>

int Comment::next_id_ = 1;

Comment::Comment()
    : id_(0), post_id_(0), author_id_(0), created_(0), collapsed_(false) {}

Comment::Comment(int post_id, int author_id, const std::string& text, const Time& created)
    : Comment() {
    const std::string clean = TextParser::trim(text);
    if (post_id <= 0 || author_id <= 0) {
        throw ValidationError("A comment needs a post and an author");
    }
    if (clean.empty()) {
        throw ValidationError("Comment cannot be empty");
    }
    if (clean.size() > kMaxText) {
        throw ValidationError("Comment can be at most 300 characters");
    }
    id_ = next_id_++;
    post_id_ = post_id;
    author_id_ = author_id;
    text_ = clean;
    created_ = created;
}

Comment::~Comment() {
    for (Comment* reply : replies_) {
        delete reply;
    }
}

void Comment::set_next_id(int next_id) {
    if (next_id < 1) {
        throw std::invalid_argument("Next comment ID must be positive");
    }
    next_id_ = next_id;
}

int Comment::peek_next_id() { return next_id_; }

int Comment::id() const { return id_; }
int Comment::post_id() const { return post_id_; }
int Comment::author_id() const { return author_id_; }
const std::string& Comment::text() const { return text_; }
const Time& Comment::created() const { return created_; }
const Array<Comment*>& Comment::replies() const { return replies_; }
bool Comment::is_collapsed() const { return collapsed_; }
void Comment::set_collapsed(bool collapsed) { collapsed_ = collapsed; }

void Comment::add_reply(Comment* reply) {
    if (reply == nullptr) {
        throw std::invalid_argument("Reply is missing");
    }
    if (reply == this || reply->post_id_ != post_id_) {
        throw std::invalid_argument("Reply belongs to another post");
    }
    replies_.push_back(reply);
}

bool Comment::remove_reply(int reply_id) {
    for (auto it = replies_.begin(); it != replies_.end(); ++it) {
        if ((*it)->id_ == reply_id) {
            delete *it;
            replies_.erase(it);
            return true;
        }
    }
    for (Comment* reply : replies_) {
        if (reply->remove_reply(reply_id)) {
            return true;
        }
    }
    return false;
}

Comment* Comment::find(int target_id) {
    if (id_ == target_id) {
        return this;
    }
    for (Comment* reply : replies_) {
        if (Comment* found = reply->find(target_id)) {
            return found;
        }
    }
    return nullptr;
}

int Comment::thread_size() const {
    int total = 1;
    for (const Comment* reply : replies_) {
        total += reply->thread_size();
    }
    return total;
}

int Comment::max_id() const {
    int largest = id_;
    for (const Comment* reply : replies_) {
        largest = std::max(largest, reply->max_id());
    }
    return largest;
}

void Comment::forget_user(int user_id) {
    remove_like(user_id);
    for (auto it = replies_.begin(); it != replies_.end();) {
        if ((*it)->author_id_ == user_id) {
            delete *it;
            it = replies_.erase(it);
        } else {
            (*it)->forget_user(user_id);
            ++it;
        }
    }
}

void Comment::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_i32(out, post_id_);
    BinaryIO::write_i32(out, author_id_);
    BinaryIO::write_string(out, text_);
    created_.write(out);
    BinaryIO::write_bool(out, collapsed_);
    write_likes(out);
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(replies_.size()));
    for (const Comment* reply : replies_) {
        reply->write(out);  // the same code at every level
    }
}

void Comment::read(std::istream& in) {
    read_at_depth(in, 0);
}

void Comment::read_at_depth(std::istream& in, int depth) {
    if (depth > kMaxDepth) {
        throw std::runtime_error("Comment replies are nested too deeply");
    }
    id_ = BinaryIO::read_i32(in);
    post_id_ = BinaryIO::read_i32(in);
    author_id_ = BinaryIO::read_i32(in);
    text_ = BinaryIO::read_string(in);
    created_.read(in);
    collapsed_ = BinaryIO::read_bool(in);
    read_likes(in);
    if (id_ <= 0 || post_id_ <= 0 || author_id_ <= 0 || text_.empty()) {
        throw std::runtime_error("Damaged comment record");
    }

    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count > 100000) {
        throw std::runtime_error("Too many replies in comment record");
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        Comment* reply = new Comment();
        try {
            reply->read_at_depth(in, depth + 1);
            add_reply(reply);
        } catch (...) {
            delete reply;
            throw;
        }
    }
}
