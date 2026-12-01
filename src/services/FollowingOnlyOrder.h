#pragma once

#include "services/NewestFirstOrder.h"

// Newest first, but only posts by people you follow (your own are left out).
class FollowingOnlyOrder : public NewestFirstOrder {
public:
    bool keep(const Post& post, const Account& viewer) const override;
    std::string name() const override;
};
