#pragma once

#include "services/UndoableAction.h"

class Post;
class PostManager;

// A deleted post waiting five seconds before it is gone for good (I7).
// While pending, the action owns the post; undo() hands it back to the
// PostManager and commit() lets the manager destroy it with every cascade.
class DeletePostAction : public UndoableAction {
public:
    static constexpr float kUndoSeconds = 5.0f;

    DeletePostAction(PostManager& manager, Post* post);
    ~DeletePostAction() override;  // deletes the post if still pending

    void undo() override;
    void commit() override;
    std::string description() const override;

    int post_id() const;
    const Post* post() const;

private:
    PostManager& manager_;
    Post* post_;  // owned until undo() or commit()
};
