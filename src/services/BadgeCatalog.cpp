#include "services/BadgeCatalog.h"
#include "core/Array.h"

#include "models/FirstPostBadge.h"
#include "models/StreakBadge.h"

BadgeCatalog::BadgeCatalog() {
    badges_.push_back(new FirstPostBadge());
    badges_.push_back(new StreakBadge(3));
    badges_.push_back(new StreakBadge(7));
}

BadgeCatalog::~BadgeCatalog() {
    for (Badge* badge : badges_) {
        delete badge;
    }
}

const Array<Badge*>& BadgeCatalog::all() const { return badges_; }

Array<const Badge*> BadgeCatalog::earned(const Profile& profile) const {
    Array<const Badge*> result;
    for (const Badge* badge : badges_) {
        if (badge->is_earned(profile)) {  // each badge decides for itself
            result.push_back(badge);
        }
    }
    return result;
}
