#pragma once

#include <iosfwd>
#include <vector>

class Account;
class Post;

// An account together with its posts (R1), built by composition: it refers to
// the account and posts that already exist and never copies them. Every count
// is a const member function that only reads.
class Profile {
public:
    Profile(const Account& account, const std::vector<const Post*>& posts);

    const Account& account() const;
    const std::vector<const Post*>& posts() const;

    int post_count() const;
    int follower_count() const;
    int following_count() const;
    int total_likes() const;
    int total_comments() const;
    int best_streak() const;

    // The profile summary written to export_<username>.txt (D5).
    friend std::ostream& operator<<(std::ostream& out, const Profile& profile);

private:
    const Account& account_;
    std::vector<const Post*> posts_;  // not owned
};
