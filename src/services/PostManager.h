#pragma once

#include "core/Array.h"
#include "core/EventListener.h"
#include "models/Profile.h"
#include "models/SavedCollection.h"

#include <map>
#include <string>

class Comment;
class DeletePostAction;
class EventBus;
class FeedOrder;
class FileManager;
class ImageStore;
class Post;
class UserManager;
struct PostDraft;

// Owns every post (and through them every comment), builds the feeds and
// enforces the rules of interaction (P1-P7, F1, F2, I1-I3, I7, X2, X4). It
// also keeps each person's saved collection of post Ids (P8).
// Saved to posts.dat, comments.dat and saved.dat.
class PostManager : public EventListener {
public:
    PostManager(UserManager& users, ImageStore& images, EventBus& events);
    ~PostManager() override;

    // PostManager owns the posts it holds and the pending deletes.
    PostManager(const PostManager&) = delete;
    PostManager& operator=(const PostManager&) = delete;

    // ----- Creating (C1) -----
    Post* create_post(const PostDraft& draft, int author_id);
    // Adds a post built elsewhere (sample data). Takes ownership.
    Post* add(Post* post);

    // ----- Finding and feeds (F1, F2) -----
    Post* find(int post_id) const;
    const Array<Post*>& all() const;
    bool can_view(const Post& post, int viewer_id) const;  // the visibility rule
    Array<Post*> home_feed(int viewer_id, const FeedOrder& order) const;
    Array<Post*> explore(int viewer_id) const;
    Array<Post*> notices(int viewer_id) const;
    Array<Post*> lost_and_found(int viewer_id) const;
    Array<Post*> posts_by(int author_id, int viewer_id) const;
    Array<Post*> group_feed(int group_id) const;
    Profile profile_of(int account_id, int viewer_id) const;

    // ----- Editing and deleting (P5, I7) -----
    void edit_caption(int post_id, int requester_id, const std::string& caption);
    void delete_post(int post_id, int requester_id);  // undoable for 5 seconds
    void delete_group_post(int post_id);               // a moderator's decision, already checked
    bool undo_delete();
    bool has_pending_delete() const;
    void update(float seconds);                        // commits expired deletes
    void commit_pending();

    // ----- Interaction (I1-I3, P4, X4) -----
    bool toggle_like(int post_id, int user_id);  // true when liked afterwards
    Comment* add_comment(int post_id, int author_id, const std::string& text,
                         int parent_comment_id = 0);
    void delete_comment(int post_id, int comment_id, int requester_id);
    bool toggle_comment_like(int post_id, int comment_id, int user_id);
    bool comment_visible(const Post& post, const Comment& comment, int viewer_id) const;
    bool vote(int post_id, int user_id, int option);
    void claim(int post_id, int user_id);

    // ----- Saved collections (P8) -----
    // Saves or unsaves a post the user can see; true when saved afterwards.
    bool toggle_save(int post_id, int user_id);
    bool is_saved(int post_id, int user_id) const;
    // The posts in that person's collection that still exist and that they
    // may still see, newest save first.
    Array<Post*> saved_posts(int user_id) const;

    void on_event(const AppEvent& event) override;

    // ----- Files (D1) -----
    int revision() const;
    bool is_changed() const;
    void mark_changed();
    void save(const FileManager& files);
    void load(const FileManager& files);

private:
    friend class DeletePostAction;  // hands posts back through restore()/destroy()

    void restore(Post* post);
    void destroy(Post* post);
    void delete_unused_images(const Array<std::string>& names);
    Post* require(int post_id) const;
    Post* require_visible(int post_id, int viewer_id) const;
    void purge_user(int user_id);
    void purge_group(int group_id);
    void clear();

    UserManager& users_;
    ImageStore& images_;
    EventBus& events_;
    Array<Post*> posts_;               // owned
    Array<DeletePostAction*> pending_; // owned
    std::map<int, SavedCollection> saved_;  // account Id -> its collection (post Ids only)
    bool changed_;
    int revision_;
};
