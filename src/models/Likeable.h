#pragma once

#include <iosfwd>
#include <vector>

// The like behaviour shared by posts and comments (I1, I3). The list of
// likers and the count live in one place, so they can never disagree.
class Likeable {
public:
    virtual ~Likeable() = default;

    // Returns true when the user likes the object after the call.
    bool toggle_like(int user_id);
    bool remove_like(int user_id);

    bool is_liked_by(int user_id) const;
    int like_count() const;
    const std::vector<int>& liker_ids() const;

protected:
    void write_likes(std::ostream& out) const;
    void read_likes(std::istream& in);

private:
    std::vector<int> liker_ids_;
};
