#include "services/DeletePostAction.h"

#include "models/Post.h"
#include "services/PostManager.h"

#include <stdexcept>

DeletePostAction::DeletePostAction(PostManager& manager, Post* post)
    : UndoableAction(kUndoSeconds), manager_(manager), post_(post) {
    if (post == nullptr) {
        throw std::invalid_argument("Nothing to delete");
    }
}

DeletePostAction::~DeletePostAction() {
    delete post_;
}

void DeletePostAction::undo() {
    if (post_ != nullptr) {
        Post* post = post_;
        post_ = nullptr;
        manager_.restore(post);
    }
}

void DeletePostAction::commit() {
    if (post_ != nullptr) {
        Post* post = post_;
        post_ = nullptr;
        manager_.destroy(post);
    }
}

std::string DeletePostAction::description() const { return "Post deleted"; }
int DeletePostAction::post_id() const { return post_ == nullptr ? 0 : post_->id(); }
const Post* DeletePostAction::post() const { return post_; }
