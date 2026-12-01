#pragma once

#include "models/Badge.h"

// Received at least `likes` likes across all posts.
class WellLikedBadge : public Badge {
public:
    explicit WellLikedBadge(int likes);

    std::string name() const override;
    std::string description() const override;
    bool is_earned(const Profile& profile) const override;

private:
    int likes_;
};
