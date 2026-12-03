#pragma once

#include "core/Array.h"
#include "core/EventListener.h"
#include "core/Match.h"
#include "core/SearchTerm.h"
#include "models/RecentSearches.h"

#include <map>
#include <string>
#include <utility>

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
    Array<Account*> find_people(const std::string& query, int viewer_id) const;
    Array<Post*> find_posts(const std::string& query, int viewer_id) const;
    Array<std::string> find_tags(const std::string& query) const;
    Array<Post*> posts_with_tag(const std::string& tag, int viewer_id) const;
    Array<std::pair<std::string, int>> top_tags(std::size_t count) const;

    // How well a person matches: the better of username and display name,
    // or Exact when the term is their roll number. Every people search box
    // (Explore, chats, followers lists) uses this one rule (Q1).
    static Match match_person(const SearchTerm& term, const Account& account);

    // ----- Recent searches (Q3) -----
    // Remembers a finished search for that person; the history bounds itself.
    void remember(int account_id, const std::string& typed);
    // That person's history, newest first (empty when they have none).
    const RecentSearches& recent(int account_id) const;
    void forget_recent(int account_id, std::size_t index);
    void clear_recent(int account_id);

    void rebuild_tags();
    void on_event(const AppEvent& event) override;

    bool is_changed() const;
    void save(const FileManager& files);
    // Reads tags.txt and recent_searches.txt; rebuilds the tag index instead
    // when tags.txt is missing or damaged. Returns false when it had to rebuild.
    bool load(const FileManager& files);

private:
    void index_post(const Post& post);
    void unindex_post(int post_id);

    UserManager& users_;
    PostManager& posts_;
    std::map<std::string, Array<int>> tags_;  // tag -> post Ids
    std::map<int, RecentSearches> recent_;     // account Id -> history
    bool changed_;
};
