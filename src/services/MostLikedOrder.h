#pragma once

#include "services/FeedOrder.h"

// Most liked first; equal likes fall back to newest first.
class MostLikedOrder : public FeedOrder {
public:
    bool operator()(const Post* a, const Post* b) const override;
    std::string name() const override;
};
