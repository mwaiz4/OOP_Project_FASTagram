#pragma once

#include "core/Array.h"

class Badge;
class Profile;

// Owns the list of achievements (X8) and asks each badge whether a profile
// has earned it.
class BadgeCatalog {
public:
    BadgeCatalog();
    ~BadgeCatalog();

    BadgeCatalog(const BadgeCatalog&) = delete;
    BadgeCatalog& operator=(const BadgeCatalog&) = delete;

    const Array<Badge*>& all() const;
    Array<const Badge*> earned(const Profile& profile) const;

private:
    Array<Badge*> badges_;  // owned
};
