#include "models/Likeable.h"
#include "core/Array.h"

#include "core/BinaryIO.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

bool Likeable::toggle_like(int user_id) {
    if (user_id <= 0) {
        throw std::invalid_argument("User ID must be positive");
    }
    const auto found = std::find(liker_ids_.begin(), liker_ids_.end(), user_id);
    if (found != liker_ids_.end()) {
        liker_ids_.erase(found);
        return false;
    }
    liker_ids_.push_back(user_id);
    return true;
}

bool Likeable::remove_like(int user_id) {
    const auto found = std::find(liker_ids_.begin(), liker_ids_.end(), user_id);
    if (found == liker_ids_.end()) {
        return false;
    }
    liker_ids_.erase(found);
    return true;
}

bool Likeable::is_liked_by(int user_id) const {
    return std::find(liker_ids_.begin(), liker_ids_.end(), user_id) != liker_ids_.end();
}

int Likeable::like_count() const {
    return static_cast<int>(liker_ids_.size());
}

const Array<int>& Likeable::liker_ids() const {
    return liker_ids_;
}

void Likeable::write_likes(std::ostream& out) const {
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(liker_ids_.size()));
    for (int user_id : liker_ids_) {
        BinaryIO::write_i32(out, user_id);
    }
}

void Likeable::read_likes(std::istream& in) {
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count > 1000000) {
        throw std::runtime_error("Like count is too large");
    }
    Array<int> ids;
    ids.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const int user_id = BinaryIO::read_i32(in);
        if (user_id <= 0 || std::find(ids.begin(), ids.end(), user_id) != ids.end()) {
            throw std::runtime_error("Invalid or duplicate user ID in likes");
        }
        ids.push_back(user_id);
    }
    liker_ids_.swap(ids);
}
