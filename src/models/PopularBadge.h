#pragma once

#include "models/Badge.h"

// Has at least `followers` followers.
class PopularBadge : public Badge {
public:
    explicit PopularBadge(int followers);

    std::string name() const override;
    std::string description() const override;
    bool is_earned(const Profile& profile) const override;

private:
    int followers_;
};
