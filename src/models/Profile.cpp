#include "models/Profile.h"
#include "core/Array.h"

#include "models/Account.h"
#include "models/Post.h"

#include <ostream>

Profile::Profile(const Account& account, const Array<const Post*>& posts)
    : account_(account), posts_(posts) {}

const Account& Profile::account() const { return account_; }
const Array<const Post*>& Profile::posts() const { return posts_; }
int Profile::post_count() const { return static_cast<int>(posts_.size()); }
int Profile::follower_count() const { return account_.follower_count(); }
int Profile::following_count() const { return account_.following_count(); }
int Profile::best_streak() const { return account_.best_streak(); }

int Profile::total_likes() const {
    int total = 0;
    for (const Post* post : posts_) {
        total += post->like_count();
    }
    return total;
}

int Profile::total_comments() const {
    int total = 0;
    for (const Post* post : posts_) {
        total += post->comment_count();
    }
    return total;
}

std::ostream& operator<<(std::ostream& out, const Profile& profile) {
    const Account& account = profile.account_;
    out << "FASTagram profile summary\n";
    out << "=========================\n";
    out << "Name:      " << account.display_name() << '\n';
    out << "Username:  @" << account.username() << '\n';
    out << "Account:   " << account.badge() << " (" << account.subtitle() << ")\n";
    out << "Bio:       " << (account.bio().empty() ? "-" : account.bio()) << '\n';
    out << "Private:   " << (account.is_private() ? "yes" : "no") << '\n';
    out << "Joined:    " << account.created() << '\n';
    out << '\n';
    out << "Posts:     " << profile.post_count() << '\n';
    out << "Followers: " << profile.follower_count() << '\n';
    out << "Following: " << profile.following_count() << '\n';
    out << "Likes received:    " << profile.total_likes() << '\n';
    out << "Comments received: " << profile.total_comments() << '\n';
    out << "Best streak:       " << profile.best_streak() << " day(s)\n";
    out << '\n';
    out << "Posts (newest first)\n";
    out << "--------------------\n";
    for (auto it = profile.posts_.rbegin(); it != profile.posts_.rend(); ++it) {
        const Post* post = *it;
        out << post->created() << "  [" << post->kind_label() << "]  " << post->search_text()
            << "  (" << post->like_count() << " likes, " << post->comment_count()
            << " comments)\n";
    }
    return out;
}
