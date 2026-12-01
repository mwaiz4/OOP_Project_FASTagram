#pragma once

#include "core/EventListener.h"
#include "services/SearchResult.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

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

    std::vector<SearchResult> find_people(const std::string& query, int viewer_id) const;
    std::vector<Post*> find_posts(const std::string& query, int viewer_id) const;
    std::vector<std::string> find_tags(const std::string& query) const;
    std::vector<Post*> posts_with_tag(const std::string& tag, int viewer_id) const;
    std::vector<std::pair<std::string, int>> top_tags(std::size_t count) const;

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
