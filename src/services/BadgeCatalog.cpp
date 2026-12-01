#include "services/BadgeCatalog.h"

#include "models/FirstPostBadge.h"
#include "models/PopularBadge.h"
#include "models/StreakBadge.h"
#include "models/WellLikedBadge.h"

BadgeCatalog::BadgeCatalog() {
    badges_.push_back(new FirstPostBadge());
    badges_.push_back(new StreakBadge(3));
    badges_.push_back(new StreakBadge(7));
    badges_.push_back(new PopularBadge(5));
    badges_.push_back(new WellLikedBadge(10));
}

BadgeCatalog::~BadgeCatalog() {
    for (Badge* badge : badges_) {
        delete badge;
    }
}

const std::vector<Badge*>& BadgeCatalog::all() const { return badges_; }

std::vector<const Badge*> BadgeCatalog::earned(const Profile& profile) const {
    std::vector<const Badge*> result;
    for (const Badge* badge : badges_) {
        if (badge->is_earned(profile)) {  // each badge decides for itself
            result.push_back(badge);
        }
    }
    return result;
}
