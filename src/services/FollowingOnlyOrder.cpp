#include "services/FollowingOnlyOrder.h"

#include "models/Account.h"
#include "models/Post.h"

bool FollowingOnlyOrder::keep(const Post& post, const Account& viewer) const {
    return viewer.is_following(post.author_id());
}

std::string FollowingOnlyOrder::name() const { return "Following"; }
