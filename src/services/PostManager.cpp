#include "services/PostManager.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/EventBus.h"
#include "core/FileError.h"
#include "core/PermissionError.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/Comment.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PollPost.h"
#include "models/PostFactory.h"
#include "services/DeletePostAction.h"
#include "services/FeedOrder.h"
#include "services/FileManager.h"
#include "services/ImageStore.h"
#include "services/NewestFirstOrder.h"
#include "services/UserManager.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace {

void sort_newest_first(Array<Post*>& posts) {
    const NewestFirstOrder newest;
    std::sort(posts.begin(), posts.end(),
              [&newest](const Post* a, const Post* b) { return newest(a, b); });
}

} // namespace

PostManager::PostManager(UserManager& users, ImageStore& images, EventBus& events)
    : users_(users), images_(images), events_(events), changed_(false), revision_(0) {}

PostManager::~PostManager() {
    clear();
}

void PostManager::clear() {
    for (DeletePostAction* action : pending_) {
        delete action;  // deletes its post too
    }
    for (Post* post : posts_) {
        delete post;
    }
    pending_.clear();
    posts_.clear();
    saved_.clear();
}

// ----- Creating -----

Post* PostManager::create_post(const PostDraft& draft, int author_id) {
    const Account* author = users_.find(author_id);
    if (author == nullptr) {
        throw ValidationError("You need to be signed in to post");
    }
    Post* post = PostFactory::create(draft, *author, Time::now());
    posts_.push_back(post);
    users_.record_post(author_id, post->created());
    mark_changed();

    AppEvent created{EventType::PostCreated};
    created.actor_id = author_id;
    created.post_id = post->id();
    created.group_id = post->group_id();
    events_.publish(created);

    if (const auto* notice = dynamic_cast<const NoticePost*>(post)) {
        AppEvent published{EventType::NoticePublished};
        published.actor_id = author_id;
        published.post_id = post->id();
        published.detail = notice->title();
        events_.publish(published);
    }
    return post;
}

Post* PostManager::add(Post* post) {
    if (post == nullptr || find(post->id()) != nullptr) {
        delete post;
        throw std::invalid_argument("Cannot add this post");
    }
    posts_.push_back(post);
    mark_changed();
    AppEvent created{EventType::PostCreated};
    created.actor_id = post->author_id();
    created.post_id = post->id();
    created.group_id = post->group_id();
    events_.publish(created);
    return post;
}

// ----- Finding and feeds -----

Post* PostManager::find(int post_id) const {
    for (Post* post : posts_) {
        if (post->id() == post_id) {
            return post;
        }
    }
    return nullptr;
}

const Array<Post*>& PostManager::all() const { return posts_; }

Post* PostManager::require(int post_id) const {
    Post* post = find(post_id);
    if (post == nullptr) {
        throw ValidationError("That post no longer exists");
    }
    return post;
}

Post* PostManager::require_visible(int post_id, int viewer_id) const {
    Post* post = require(post_id);
    if (post->group_id() == 0 && !can_view(*post, viewer_id)) {
        throw PermissionError("You cannot see this post");
    }
    return post;
}

bool PostManager::can_view(const Post& post, int viewer_id) const {
    if (post.group_id() != 0) {
        return false;  // group posts are shown only inside their group, by role
    }
    return users_.can_see_content(viewer_id, post.author_id());
}

Array<Post*> PostManager::home_feed(int viewer_id, const FeedOrder& order) const {
    const Account* viewer = users_.find(viewer_id);
    Array<Post*> feed;
    if (viewer == nullptr) {
        return feed;
    }
    for (Post* post : posts_) {
        const int author = post->author_id();
        const bool followed = author == viewer_id || viewer->is_following(author);
        if (post->is_pinned() || !followed || !can_view(*post, viewer_id) ||
            viewer->has_muted(author) || !order.keep(*post, *viewer)) {
            continue;
        }
        feed.push_back(post);
    }
    // One sort through the functor it was given; the feed never looks at kinds.
    std::sort(feed.begin(), feed.end(),
              [&order](const Post* a, const Post* b) { return order(a, b); });
    return feed;
}

Array<Post*> PostManager::explore(int viewer_id) const {
    const Account* viewer = users_.find(viewer_id);
    Array<Post*> result;
    for (Post* post : posts_) {
        const Account* author = users_.find(post->author_id());
        if (author == nullptr || post->is_pinned() || post->author_id() == viewer_id ||
            !can_view(*post, viewer_id) || (viewer != nullptr && viewer->has_muted(author->id()))) {
            continue;
        }
        if (author->is_private()) {
            continue;  // explore shows public posts only
        }
        result.push_back(post);
    }
    sort_newest_first(result);
    return result;
}

Array<Post*> PostManager::notices(int viewer_id) const {
    Array<Post*> result;
    for (Post* post : posts_) {
        if (post->is_pinned() && can_view(*post, viewer_id)) {
            result.push_back(post);
        }
    }
    sort_newest_first(result);
    return result;
}

Array<Post*> PostManager::lost_and_found(int viewer_id) const {
    Array<Post*> result;
    for (Post* post : posts_) {
        if (dynamic_cast<LostFoundPost*>(post) != nullptr && can_view(*post, viewer_id)) {
            result.push_back(post);
        }
    }
    sort_newest_first(result);
    return result;
}

Array<Post*> PostManager::posts_by(int author_id, int viewer_id) const {
    Array<Post*> result;
    for (Post* post : posts_) {
        if (post->author_id() == author_id && can_view(*post, viewer_id)) {
            result.push_back(post);
        }
    }
    sort_newest_first(result);
    return result;
}

Array<Post*> PostManager::group_feed(int group_id) const {
    Array<Post*> result;
    for (Post* post : posts_) {
        if (group_id > 0 && post->group_id() == group_id) {
            result.push_back(post);
        }
    }
    sort_newest_first(result);
    return result;
}

Profile PostManager::profile_of(int account_id, int viewer_id) const {
    const Account* account = users_.find(account_id);
    if (account == nullptr) {
        throw ValidationError("That account no longer exists");
    }
    Array<const Post*> posts;
    for (const Post* post : posts_) {
        if (post->author_id() == account_id && post->group_id() == 0 &&
            (account_id == viewer_id || can_view(*post, viewer_id))) {
            posts.push_back(post);
        }
    }
    std::sort(posts.begin(), posts.end(), [](const Post* a, const Post* b) { return *a < *b; });
    return Profile(*account, posts);
}

// ----- Editing and deleting -----

void PostManager::edit_caption(int post_id, int requester_id, const std::string& caption) {
    Post* post = require(post_id);
    if (post->author_id() != requester_id) {
        throw PermissionError("Only the author can edit this post");
    }
    post->set_caption(caption);
    mark_changed();
    AppEvent event{EventType::PostEdited};
    event.actor_id = requester_id;
    event.post_id = post_id;
    events_.publish(event);
}

void PostManager::delete_post(int post_id, int requester_id) {
    Post* post = require(post_id);
    const Account* requester = users_.find(requester_id);
    // The permission is asked from the account, polymorphically (P5).
    if (requester == nullptr || !requester->can_delete_post(post->author_id())) {
        throw PermissionError("You cannot delete this post");
    }
    posts_.erase(std::remove(posts_.begin(), posts_.end(), post), posts_.end());
    pending_.push_back(new DeletePostAction(*this, post));
    mark_changed();
}

void PostManager::delete_group_post(int post_id) {
    Post* post = require(post_id);
    posts_.erase(std::remove(posts_.begin(), posts_.end(), post), posts_.end());
    pending_.push_back(new DeletePostAction(*this, post));
    mark_changed();
}

bool PostManager::undo_delete() {
    if (pending_.empty()) {
        return false;
    }
    DeletePostAction* action = pending_.back();
    pending_.pop_back();
    action->undo();
    delete action;
    return true;
}

bool PostManager::has_pending_delete() const { return !pending_.empty(); }

void PostManager::update(float seconds) {
    for (auto it = pending_.begin(); it != pending_.end();) {
        if ((*it)->tick(seconds)) {
            DeletePostAction* action = *it;
            it = pending_.erase(it);
            action->commit();
            delete action;
        } else {
            ++it;
        }
    }
}

void PostManager::commit_pending() {
    while (!pending_.empty()) {
        DeletePostAction* action = pending_.front();
        pending_.erase(pending_.begin());
        action->commit();
        delete action;
    }
}

void PostManager::restore(Post* post) {
    posts_.push_back(post);
    mark_changed();
    AppEvent event{EventType::PostRestored};
    event.actor_id = post->author_id();
    event.post_id = post->id();
    events_.publish(event);
}

void PostManager::destroy(Post* post) {
    // Listeners remove notifications and tag lines while the Id is still known.
    AppEvent event{EventType::PostDeleted};
    event.actor_id = post->author_id();
    event.post_id = post->id();
    events_.publish(event);

    // The saved entries go with the post (section 7): collections hold Ids,
    // so nothing else refers to it.
    for (auto& entry : saved_) {
        entry.second.remove(post->id());
    }

    const Array<std::string> images = post->image_names();
    delete post;  // its destructor deletes its comments
    delete_unused_images(images);
    mark_changed();
}

void PostManager::delete_unused_images(const Array<std::string>& names) {
    for (const std::string& name : names) {
        bool used = false;
        for (const Post* other : posts_) {
            const Array<std::string> others = other->image_names();
            if (std::find(others.begin(), others.end(), name) != others.end()) {
                used = true;
                break;
            }
        }
        for (const DeletePostAction* action : pending_) {
            if (action->post() != nullptr) {
                const Array<std::string> others = action->post()->image_names();
                used = used || std::find(others.begin(), others.end(), name) != others.end();
            }
        }
        if (!used) {
            images_.delete_file(name);
        }
    }
}

// ----- Interaction -----

bool PostManager::toggle_like(int post_id, int user_id) {
    Post* post = require_visible(post_id, user_id);
    const bool liked = post->toggle_like(user_id);  // list and count change together
    mark_changed();
    if (liked) {
        AppEvent event{EventType::PostLiked};
        event.actor_id = user_id;
        event.target_user_id = post->author_id();
        event.post_id = post_id;
        events_.publish(event);
    }
    return liked;
}

Comment* PostManager::add_comment(int post_id, int author_id, const std::string& text,
                                  int parent_comment_id) {
    Post* post = require_visible(post_id, author_id);
    if (users_.find(author_id) == nullptr) {
        throw ValidationError("You need to be signed in to comment");
    }
    Comment* parent = nullptr;
    if (parent_comment_id != 0) {
        parent = post->find_comment(parent_comment_id);
        if (parent == nullptr) {
            throw ValidationError("That comment no longer exists");
        }
    }
    auto* comment = new Comment(post_id, author_id, text, Time::now());
    if (parent != nullptr) {
        parent->add_reply(comment);
    } else {
        post->add_comment(comment);
    }
    mark_changed();

    AppEvent event{parent != nullptr ? EventType::ReplyAdded : EventType::CommentAdded};
    event.actor_id = author_id;
    event.target_user_id = parent != nullptr ? parent->author_id() : post->author_id();
    event.post_id = post_id;
    event.comment_id = comment->id();
    event.detail = comment->text();
    events_.publish(event);
    return comment;
}

void PostManager::delete_comment(int post_id, int comment_id, int requester_id) {
    Post* post = require(post_id);
    const Comment* comment = post->find_comment(comment_id);
    const Account* requester = users_.find(requester_id);
    if (comment == nullptr) {
        throw ValidationError("That comment no longer exists");
    }
    if (requester == nullptr ||
        !requester->can_delete_comment(comment->author_id(), post->author_id())) {
        throw PermissionError("You cannot delete this comment");
    }
    post->remove_comment(comment_id);
    mark_changed();
    AppEvent event{EventType::CommentDeleted};
    event.actor_id = requester_id;
    event.post_id = post_id;
    event.comment_id = comment_id;
    events_.publish(event);
}

bool PostManager::toggle_comment_like(int post_id, int comment_id, int user_id) {
    Post* post = require_visible(post_id, user_id);
    Comment* comment = post->find_comment(comment_id);
    if (comment == nullptr) {
        throw ValidationError("That comment no longer exists");
    }
    const bool liked = comment->toggle_like(user_id);
    mark_changed();
    if (liked) {
        AppEvent event{EventType::CommentLiked};
        event.actor_id = user_id;
        event.target_user_id = comment->author_id();
        event.post_id = post_id;
        event.comment_id = comment_id;
        events_.publish(event);
    }
    return liked;
}

bool PostManager::comment_visible(const Post& post, const Comment& comment, int viewer_id) const {
    if (users_.are_hidden(viewer_id, comment.author_id()) && viewer_id != comment.author_id()) {
        return false;  // blocked people vanish everywhere
    }
    const Account* owner = users_.find(post.author_id());
    if (owner != nullptr && owner->has_restricted(comment.author_id())) {
        // A restricted person's comments are seen only by the pair (R4).
        return viewer_id == comment.author_id() || viewer_id == owner->id();
    }
    return true;
}

bool PostManager::vote(int post_id, int user_id, int option) {
    auto* poll = dynamic_cast<PollPost*>(require(post_id));
    if (poll == nullptr) {
        throw ValidationError("That post is not a poll");
    }
    if (option < 0) {
        throw ValidationError("Pick an option");
    }
    const bool counted = poll->vote(user_id, static_cast<std::size_t>(option));
    if (counted) {
        mark_changed();
        AppEvent event{EventType::PollVoted};
        event.actor_id = user_id;
        event.post_id = post_id;
        events_.publish(event);
    }
    return counted;
}

void PostManager::claim(int post_id, int user_id) {
    auto* item = dynamic_cast<LostFoundPost*>(require(post_id));
    if (item == nullptr) {
        throw ValidationError("That post is not a lost-and-found item");
    }
    item->claim(user_id);  // the post enforces its own rule
    mark_changed();
    AppEvent event{EventType::ItemClaimed};
    event.actor_id = user_id;
    event.post_id = post_id;
    events_.publish(event);
}

// ----- Listening -----

void PostManager::on_event(const AppEvent& event) {
    if (event.type == EventType::AccountDeleted) {
        purge_user(event.actor_id);
    } else if (event.type == EventType::GroupDeleted) {
        purge_group(event.group_id);
    }
}

void PostManager::purge_user(int user_id) {
    // Pending deletes of their posts are finished first.
    for (auto it = pending_.begin(); it != pending_.end();) {
        if ((*it)->post() != nullptr && (*it)->post()->author_id() == user_id) {
            DeletePostAction* action = *it;
            it = pending_.erase(it);
            action->commit();
            delete action;
        } else {
            ++it;
        }
    }
    Array<Post*> theirs;
    for (Post* post : posts_) {
        if (post->author_id() == user_id) {
            theirs.push_back(post);
        } else {
            post->forget_user(user_id);  // their likes, votes and comments go
        }
    }
    for (Post* post : theirs) {
        posts_.erase(std::remove(posts_.begin(), posts_.end(), post), posts_.end());
        destroy(post);
    }
    saved_.erase(user_id);
    mark_changed();
}

void PostManager::purge_group(int group_id) {
    Array<Post*> group_posts = group_feed(group_id);
    for (Post* post : group_posts) {
        posts_.erase(std::remove(posts_.begin(), posts_.end(), post), posts_.end());
        destroy(post);
    }
}

// ----- Saved collections (P8) -----

bool PostManager::toggle_save(int post_id, int user_id) {
    require_visible(post_id, user_id);
    auto found = saved_.find(user_id);
    if (found == saved_.end()) {
        found = saved_.emplace(user_id, SavedCollection(user_id)).first;
    }
    const bool saved = found->second.toggle(post_id);
    if (found->second.empty()) {
        saved_.erase(found);
    }
    mark_changed();
    return saved;
}

bool PostManager::is_saved(int post_id, int user_id) const {
    const auto found = saved_.find(user_id);
    return found != saved_.end() && found->second.contains(post_id);
}

Array<Post*> PostManager::saved_posts(int user_id) const {
    Array<Post*> result;
    const auto found = saved_.find(user_id);
    if (found == saved_.end()) {
        return result;
    }
    for (int id : found->second.post_ids()) {
        Post* post = find(id);
        if (post != nullptr && can_view(*post, user_id)) {
            result.push_back(post);
        }
    }
    return result;
}

// ----- Files -----

int PostManager::revision() const { return revision_; }
bool PostManager::is_changed() const { return changed_; }

void PostManager::mark_changed() {
    changed_ = true;
    ++revision_;
}

void PostManager::save(const FileManager& files) {
    files.save_binary("posts.dat", [this](std::ostream& out) {
        BinaryIO::write_header(out, static_cast<std::uint32_t>(posts_.size()));
        for (const Post* post : posts_) {
            BinaryIO::write_record(out, static_cast<std::uint8_t>(post->type()), *post);
        }
    });
    files.save_binary("comments.dat", [this](std::ostream& out) {
        Array<const Post*> with_comments;
        for (const Post* post : posts_) {
            if (!post->comments().empty()) {
                with_comments.push_back(post);
            }
        }
        BinaryIO::write_header(out, static_cast<std::uint32_t>(with_comments.size()));
        for (const Post* post : with_comments) {
            BinaryIO::write_i32(out, post->id());
            BinaryIO::write_u32(out, static_cast<std::uint32_t>(post->comments().size()));
            for (const Comment* comment : post->comments()) {
                BinaryIO::write_record(out, 1, *comment);
            }
        }
    });
    changed_ = false;
    files.save_binary("saved.dat", [this](std::ostream& out) {
        BinaryIO::write_header(out, static_cast<std::uint32_t>(saved_.size()));
        for (const auto& entry : saved_) {
            BinaryIO::write_record(out, 1, entry.second);
        }
    });
}

void PostManager::load(const FileManager& files) {
    Array<Post*> loaded;
    std::map<int, SavedCollection> saved;
    const auto find_loaded = [&loaded](int id) -> Post* {
        for (Post* post : loaded) {
            if (post->id() == id) {
                return post;
            }
        }
        return nullptr;
    };
    try {
        files.load_binary("posts.dat", [&loaded, &find_loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::string bytes;
                Post* post = PostFactory::create(BinaryIO::read_record(in, bytes));
                loaded.push_back(post);
                BinaryIO::read_into(bytes, *post);
                for (std::size_t j = 0; j + 1 < loaded.size(); ++j) {
                    if (loaded[j]->id() == post->id()) {
                        throw std::runtime_error("duplicate post Id");
                    }
                }
            }
        });
        files.load_binary("comments.dat", [&find_loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                Post* post = find_loaded(BinaryIO::read_i32(in));
                if (post == nullptr) {
                    throw std::runtime_error("comments for an unknown post");
                }
                const std::uint32_t comments = BinaryIO::read_u32(in);
                if (comments > 1000000) {
                    throw std::runtime_error("too many comments");
                }
                for (std::uint32_t c = 0; c < comments; ++c) {
                    std::string bytes;
                    if (BinaryIO::read_record(in, bytes) != 1) {
                        throw std::runtime_error("unknown comment type tag");
                    }
                    auto* comment = new Comment();
                    try {
                        BinaryIO::read_into(bytes, *comment);
                        post->add_comment(comment);
                    } catch (...) {
                        delete comment;
                        throw;
                    }
                }
            }
        });
        files.load_binary("saved.dat", [&saved, &find_loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::string bytes;
                if (BinaryIO::read_record(in, bytes) != 1) {
                    throw std::runtime_error("unknown saved collection type tag");
                }
                SavedCollection collection;
                BinaryIO::read_into(bytes, collection);
                // Entries of posts that no longer exist are dropped.
                SavedCollection kept(collection.owner_id());
                for (auto it = collection.post_ids().rbegin(); it != collection.post_ids().rend(); ++it) {
                    if (find_loaded(*it) != nullptr) {
                        kept.toggle(*it);
                    }
                }
                if (!kept.empty()) {
                    saved[kept.owner_id()] = kept;
                }
            }
        });
    } catch (...) {
        for (Post* post : loaded) {
            delete post;
        }
        throw;
    }

    clear();
    posts_ = loaded;
    saved_ = saved;
    int max_post = 0;
    int max_comment = 0;
    for (const Post* post : posts_) {
        max_post = std::max(max_post, post->id());
        for (const Comment* comment : post->comments()) {
            max_comment = std::max(max_comment, comment->max_id());
        }
    }
    Post::set_next_id(std::max(Post::peek_next_id(), max_post + 1));
    Comment::set_next_id(std::max(Comment::peek_next_id(), max_comment + 1));
    changed_ = false;
    ++revision_;
}
