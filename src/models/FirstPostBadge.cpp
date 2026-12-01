#include "models/FirstPostBadge.h"

#include "models/Profile.h"

std::string FirstPostBadge::name() const { return "First post"; }
std::string FirstPostBadge::description() const { return "Published a first post"; }
bool FirstPostBadge::is_earned(const Profile& profile) const { return profile.post_count() >= 1; }
