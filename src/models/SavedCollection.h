#pragma once

#include "core/Array.h"
#include "core/Serializable.h"

#include <cstddef>

// One person's saved posts (P8, advanced). The collection holds post Ids,
// never copies of posts: the posts stay owned by PostManager, and a saved
// entry disappears when its post is deleted (section 7). Saved to saved.dat.
class SavedCollection : public Serializable {
public:
    SavedCollection();
    explicit SavedCollection(int owner_id);

    int owner_id() const;
    bool contains(int post_id) const;
    // Saves the post, or unsaves it when already saved. Returns true when it
    // is saved afterwards.
    bool toggle(int post_id);
    void remove(int post_id);
    const Array<int>& post_ids() const;  // newest save first
    std::size_t size() const;
    bool empty() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int owner_id_;
    Array<int> post_ids_;
};
