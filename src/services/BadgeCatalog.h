#pragma once

#include <vector>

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

    const std::vector<Badge*>& all() const;
    std::vector<const Badge*> earned(const Profile& profile) const;

private:
    std::vector<Badge*> badges_;  // owned
};
