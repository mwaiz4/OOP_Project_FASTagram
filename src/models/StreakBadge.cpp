#include "models/StreakBadge.h"

#include "models/Profile.h"

#include <stdexcept>

StreakBadge::StreakBadge(int days)
    : days_(days) {
    if (days < 2) {
        throw std::invalid_argument("A streak badge needs at least 2 days");
    }
}

std::string StreakBadge::name() const { return std::to_string(days_) + "-day streak"; }

std::string StreakBadge::description() const {
    return "Posted " + std::to_string(days_) + " days in a row";
}

bool StreakBadge::is_earned(const Profile& profile) const {
    return profile.best_streak() >= days_;
}
