#pragma once

#include "core/Serializable.h"
#include "core/Time.h"
#include "models/Likeable.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include "core/Array.h"

class Comment;

// The type tag written in front of each post in posts.dat.
enum class PostType : std::uint8_t {
    Photo = 1,
    Text = 2,
    Carousel = 3,
    Poll = 4,
    Notice = 5,
    LostFound = 6,
    Video = 7
};

// The abstract base of every kind of post (section 6.2). A feed, a file or a
// notification can hold any post through a Post pointer without knowing its
// kind. Posts hold data only: drawing lives in matching view classes in
// src/ui/views (PhotoPostCard for PhotoPost, ...), so this layer never
// includes raylib or ui headers.
class Post : public Likeable, public Serializable {
public:
    static constexpr std::size_t kMaxCaption = 200;

    Post();
    Post(int author_id, const Time& created, const std::string& caption, int group_id = 0);
    ~Post() override;

    // A post owns its comments and deletes them in its destructor, so copying
    // it would make two owners: copying is not allowed.
    Post(const Post&) = delete;
    Post& operator=(const Post&) = delete;

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    int author_id() const;
    const Time& created() const;
    const std::string& caption() const;
    int group_id() const;  // 0 = public; otherwise the study group it belongs to

    // Validated by validate_caption(), which each kind may tighten.
    void set_caption(const std::string& caption);

    Array<std::string> tags() const;      // hashtags, from search_text()
    Array<std::string> mentions() const;  // @names, from search_text()

    // ----- Comments (composition, I2) -----
    void add_comment(Comment* comment);  // takes ownership
    bool remove_comment(int comment_id); // at any depth; deletes it
    Comment* find_comment(int comment_id) const;
    const Array<Comment*>& comments() const;
    int comment_count() const;           // including replies
    virtual void forget_user(int user_id);  // drops their likes and comments

    // ----- What makes each kind different -----
    virtual PostType type() const = 0;
    virtual std::string kind_label() const = 0;          // "Photo", "Poll", ...
    virtual std::string search_text() const;             // caption by default
    virtual Array<std::string> image_names() const; // files it uses (pictures, video)
    virtual bool is_pinned() const;                      // notices are pinned

    // Shared fields. Each kind overrides, calls the base version first and
    // then handles its own fields. Comments are saved in comments.dat.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    // Orders posts by time (older < newer); ties broken by Id. The feed
    // sorts with it (F1).
    friend bool operator<(const Post& lhs, const Post& rhs) noexcept;

protected:
    // Throws ValidationError when the caption is not allowed for this kind.
    // Derived constructors call it once the object is fully built.
    virtual void validate_caption(const std::string& caption) const;

private:
    int id_;
    int author_id_;
    Time created_;
    std::string caption_;
    int group_id_;
    Array<Comment*> comments_;  // owned
    static int next_id_;
};
