#include "models/PopularBadge.h"

#include "models/Profile.h"

PopularBadge::PopularBadge(int followers)
    : followers_(followers < 1 ? 1 : followers) {}

std::string PopularBadge::name() const { return "Popular"; }

std::string PopularBadge::description() const {
    return std::to_string(followers_) + " or more followers";
}

bool PopularBadge::is_earned(const Profile& profile) const {
    return profile.follower_count() >= followers_;
}
