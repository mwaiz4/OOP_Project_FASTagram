#include "models/SavedCollection.h"

#include "core/BinaryIO.h"

#include <algorithm>
#include <stdexcept>

SavedCollection::SavedCollection() : owner_id_(0) {}
SavedCollection::SavedCollection(int owner_id) : owner_id_(owner_id) {}

int SavedCollection::owner_id() const { return owner_id_; }

bool SavedCollection::contains(int post_id) const {
    return std::find(post_ids_.begin(), post_ids_.end(), post_id) != post_ids_.end();
}

bool SavedCollection::toggle(int post_id) {
    if (contains(post_id)) {
        remove(post_id);
        return false;
    }
    post_ids_.insert(post_ids_.begin(), post_id);
    return true;
}

void SavedCollection::remove(int post_id) {
    post_ids_.erase(std::remove(post_ids_.begin(), post_ids_.end(), post_id), post_ids_.end());
}

const Array<int>& SavedCollection::post_ids() const { return post_ids_; }
std::size_t SavedCollection::size() const { return post_ids_.size(); }
bool SavedCollection::empty() const { return post_ids_.empty(); }

void SavedCollection::write(std::ostream& out) const {
    BinaryIO::write_i32(out, owner_id_);
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(post_ids_.size()));
    for (int id : post_ids_) {
        BinaryIO::write_i32(out, id);
    }
}

void SavedCollection::read(std::istream& in) {
    owner_id_ = BinaryIO::read_i32(in);
    if (owner_id_ <= 0) {
        throw std::runtime_error("Saved collection without an owner");
    }
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count > 1000000) {
        throw std::runtime_error("Saved collection is too large");
    }
    Array<int> ids;
    ids.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const int id = BinaryIO::read_i32(in);
        if (id <= 0 || std::find(ids.begin(), ids.end(), id) != ids.end()) {
            throw std::runtime_error("Invalid or duplicate post Id in a saved collection");
        }
        ids.push_back(id);
    }
    post_ids_.swap(ids);
}
