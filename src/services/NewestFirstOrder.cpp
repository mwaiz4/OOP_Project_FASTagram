#include "services/NewestFirstOrder.h"

#include "models/Post.h"

bool NewestFirstOrder::operator()(const Post* a, const Post* b) const {
    return *b < *a;
}

std::string NewestFirstOrder::name() const { return "Newest"; }
