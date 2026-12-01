#pragma once

#include "models/Badge.h"

// Posted at least once a day for `days` days in a row.
class StreakBadge : public Badge {
public:
    explicit StreakBadge(int days);

    std::string name() const override;
    std::string description() const override;
    bool is_earned(const Profile& profile) const override;

private:
    int days_;
};
