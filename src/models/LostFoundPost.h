#pragma once

#include "models/Post.h"

// A lost or found item on the campus board (X4). Its status moves from Open
// to Claimed through claim(), and only the person who posted it may do that.
class LostFoundPost : public Post {
public:
    enum class Status : std::uint8_t { Open = 1, Claimed = 2 };
    static constexpr std::size_t kMaxField = 60;

    LostFoundPost();
    LostFoundPost(int author_id, const Time& created, const std::string& item,
                  const std::string& place, bool found, const std::string& details);

    const std::string& item() const;
    const std::string& place() const;
    bool is_found_item() const;  // true = "I found this", false = "I lost this"
    Status status() const;
    bool is_open() const;

    // Throws PermissionError for anyone but the poster and ValidationError
    // when the item is already claimed.
    void claim(int requester_id);

    PostType type() const override;
    std::string kind_label() const override;
    std::string search_text() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    static std::string checked(const std::string& value, const char* what);

    std::string item_;
    std::string place_;
    bool found_;
    Status status_;
};
