#pragma once

#include "core/Serializable.h"
#include "core/Time.h"
#include "models/Likeable.h"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

// A comment on a post (I2). A comment holds its own replies (composition),
// so nesting is the same code at every level, and deleting a comment deletes
// its replies. Comments share the like behaviour with posts through Likeable
// (I3).
class Comment : public Likeable, public Serializable {
public:
    static constexpr std::size_t kMaxText = 300;
    static constexpr int kMaxDepth = 16;  // guards against damaged files

    Comment();
    Comment(int post_id, int author_id, const std::string& text, const Time& created);
    ~Comment() override;

    // Comment owns its replies, so it cannot be copied.
    Comment(const Comment&) = delete;
    Comment& operator=(const Comment&) = delete;

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    int post_id() const;
    int author_id() const;
    const std::string& text() const;
    const Time& created() const;
    const std::vector<Comment*>& replies() const;

    bool is_collapsed() const;
    void set_collapsed(bool collapsed);

    void add_reply(Comment* reply);  // takes ownership
    bool remove_reply(int reply_id); // searches every level; deletes it
    Comment* find(int target_id);    // this comment or any reply
    int thread_size() const;         // 1 + all replies at every level
    int max_id() const;              // largest Id in this thread
    void forget_user(int user_id);   // drops their likes and replies

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    void read_at_depth(std::istream& in, int depth);

    int id_;
    int post_id_;
    int author_id_;
    std::string text_;
    Time created_;
    std::vector<Comment*> replies_;  // owned
    bool collapsed_;
    static int next_id_;
};
