#pragma once

#include <string>

class Profile;

// An achievement (X8). Each badge decides for itself whether a profile has
// earned it: polymorphism instead of a ladder of if statements.
class Badge {
public:
    virtual ~Badge() = default;

    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual bool is_earned(const Profile& profile) const = 0;
};
