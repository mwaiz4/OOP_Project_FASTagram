#pragma once

#include "core/EventListener.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

class Account;
class FileManager;
class Post;
class PostManager;
class UserManager;

// All searching lives here (Q1, Q2). It also keeps the tag index of
// tags.txt up to date by listening to post events, and rebuilds it from the
// posts when the file is missing or damaged.
class SearchEngine : public EventListener {
public:
    SearchEngine(UserManager& users, PostManager& posts);

    // People matching the query, best match first (exact, then starts
    // with, then contains; ties alphabetical by username).
    std::vector<Account*> find_people(const std::string& query, int viewer_id) const;
    std::vector<Post*> find_posts(const std::string& query, int viewer_id) const;
    std::vector<std::string> find_tags(const std::string& query) const;
    std::vector<Post*> posts_with_tag(const std::string& tag, int viewer_id) const;
    std::vector<std::pair<std::string, int>> top_tags(std::size_t count) const;

    // What the user typed, normalised once: trimmed, lower case, no leading
    // @ or #. Every search box goes through this, so screens never write
    // their own matching rules (Q1).
    static std::string normalise(const std::string& text);
    // How well a field matches a normalised query:
    // 3 = exact, 2 = starts with, 1 = contains, 0 = no match.
    static int match_score(const std::string& query, const std::string& field);

    void rebuild_tags();
    void on_event(const AppEvent& event) override;

    bool is_changed() const;
    void save(const FileManager& files);
    // Reads tags.txt; rebuilds the index instead when it is missing or damaged.
    // Returns false when it had to rebuild.
    bool load(const FileManager& files);

private:
    void index_post(const Post& post);
    void unindex_post(int post_id);

    UserManager& users_;
    PostManager& posts_;
    std::map<std::string, std::vector<int>> tags_;  // tag -> post Ids
    bool changed_;
};
