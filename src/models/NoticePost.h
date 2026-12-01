#pragma once

#include "models/Post.h"

// An official notice (X2), pinned above every feed. Only Faculty, Society and
// Admin accounts may publish one; PostFactory asks the account. A notice is
// one more kind of post and inherits everything posts already do.
class NoticePost : public Post {
public:
    static constexpr std::size_t kMaxTitle = 80;

    NoticePost();
    NoticePost(int author_id, const Time& created, const std::string& title,
               const std::string& body);

    const std::string& title() const;

    PostType type() const override;
    std::string kind_label() const override;
    std::string search_text() const override;
    bool is_pinned() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    static std::string checked_title(const std::string& title);
    std::string title_;
};
