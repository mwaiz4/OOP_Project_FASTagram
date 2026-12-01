#include "models/WellLikedBadge.h"

#include "models/Profile.h"

WellLikedBadge::WellLikedBadge(int likes)
    : likes_(likes < 1 ? 1 : likes) {}

std::string WellLikedBadge::name() const { return "Well liked"; }

std::string WellLikedBadge::description() const {
    return std::to_string(likes_) + " or more likes received";
}

bool WellLikedBadge::is_earned(const Profile& profile) const {
    return profile.total_likes() >= likes_;
}
