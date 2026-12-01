#pragma once

#include "services/FeedOrder.h"

// Newest posts first, using Post's operator<.
class NewestFirstOrder : public FeedOrder {
public:
    bool operator()(const Post* a, const Post* b) const override;
    std::string name() const override;
};
