#include "services/MostLikedOrder.h"

#include "models/Post.h"

bool MostLikedOrder::operator()(const Post* a, const Post* b) const {
    if (a->like_count() != b->like_count()) {
        return a->like_count() > b->like_count();
    }
    return *b < *a;
}

std::string MostLikedOrder::name() const { return "Most liked"; }
