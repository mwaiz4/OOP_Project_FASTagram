#include "services/SearchEngine.h"

#include "core/FileError.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "models/Account.h"
#include "models/Post.h"
#include "models/StudentAccount.h"
#include "services/FileManager.h"
#include "services/NewestFirstOrder.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

#include <algorithm>

SearchEngine::SearchEngine(UserManager& users, PostManager& posts)
    : users_(users), posts_(posts), changed_(false) {}

std::string SearchEngine::normalise(const std::string& text) {
    std::string query = TextParser::lower(TextParser::trim(text));
    while (!query.empty() && (query[0] == '@' || query[0] == '#')) {
        query.erase(0, 1);
    }
    return query;
}

int SearchEngine::match_score(const std::string& query, const std::string& field) {
    if (query.empty()) {
        return 0;
    }
    const std::string value = TextParser::lower(field);
    if (value == query) {
        return 3;
    }
    if (value.rfind(query, 0) == 0) {
        return 2;
    }
    return value.find(query) != std::string::npos ? 1 : 0;
}

std::vector<Account*> SearchEngine::find_people(const std::string& text, int viewer_id) const {
    const std::string query = normalise(text);
    std::vector<Account*> results;
    if (query.empty()) {
        return results;
    }
    std::vector<std::pair<int, Account*>> scored;  // score, account
    const Account* viewer = users_.find(viewer_id);
    for (Account* account : users_.all()) {
        if (account->is_hidden_from(viewer)) {
            continue;  // blocked people never appear in search
        }
        int score = std::max(match_score(query, account->username()), match_score(query, account->display_name()));
        const auto* student = dynamic_cast<const StudentAccount*>(account);
        if (student != nullptr && RollNumber::is_valid(query) &&
            student->roll_number() == RollNumber(query)) {
            score = 3;  // a roll number matches exactly through RollNumber's ==
        }
        if (score > 0) {
            scored.emplace_back(score, account);
        }
    }
    // Higher score first, then alphabetical by username.
    std::sort(scored.begin(), scored.end(), [](const std::pair<int, Account*>& a, const std::pair<int, Account*>& b) {
        if (a.first != b.first) {
            return a.first > b.first;
        }
        return a.second->username() < b.second->username();
    });
    for (const auto& entry : scored) {
        results.push_back(entry.second);
    }
    return results;
}

std::vector<Post*> SearchEngine::find_posts(const std::string& text, int viewer_id) const {
    const std::string query = normalise(text);
    std::vector<Post*> results;
    if (query.empty()) {
        return results;
    }
    for (Post* post : posts_.all()) {
        if (posts_.can_view(*post, viewer_id) && match_score(query, post->search_text()) > 0) {
            results.push_back(post);
        }
    }
    const NewestFirstOrder newest;
    std::sort(results.begin(), results.end(),
              [&newest](const Post* a, const Post* b) { return newest(a, b); });
    return results;
}

std::vector<std::string> SearchEngine::find_tags(const std::string& text) const {
    const std::string query = normalise(text);
    std::vector<std::string> results;
    if (query.empty()) {
        return results;
    }
    for (const auto& entry : tags_) {
        if (!entry.second.empty() && match_score(query, entry.first) >= 1) {
            results.push_back(entry.first);
        }
    }
    return results;
}

std::vector<Post*> SearchEngine::posts_with_tag(const std::string& tag, int viewer_id) const {
    std::vector<Post*> results;
    const auto found = tags_.find(normalise(tag));
    if (found == tags_.end()) {
        return results;
    }
    for (int id : found->second) {
        Post* post = posts_.find(id);
        if (post != nullptr && posts_.can_view(*post, viewer_id)) {
            results.push_back(post);
        }
    }
    const NewestFirstOrder newest;
    std::sort(results.begin(), results.end(),
              [&newest](const Post* a, const Post* b) { return newest(a, b); });
    return results;
}

std::vector<std::pair<std::string, int>> SearchEngine::top_tags(std::size_t count) const {
    std::vector<std::pair<std::string, int>> result;
    for (const auto& entry : tags_) {
        if (!entry.second.empty()) {
            result.emplace_back(entry.first, static_cast<int>(entry.second.size()));
        }
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.second != b.second ? a.second > b.second : a.first < b.first;
    });
    if (result.size() > count) {
        result.resize(count);
    }
    return result;
}

void SearchEngine::index_post(const Post& post) {
    if (post.group_id() != 0) {
        return;  // group posts stay private to the group
    }
    for (const std::string& tag : post.tags()) {
        std::vector<int>& ids = tags_[tag];
        if (std::find(ids.begin(), ids.end(), post.id()) == ids.end()) {
            ids.push_back(post.id());
        }
    }
    changed_ = true;
}

void SearchEngine::unindex_post(int post_id) {
    for (auto it = tags_.begin(); it != tags_.end();) {
        std::vector<int>& ids = it->second;
        ids.erase(std::remove(ids.begin(), ids.end(), post_id), ids.end());
        it = ids.empty() ? tags_.erase(it) : std::next(it);
    }
    changed_ = true;
}

void SearchEngine::rebuild_tags() {
    tags_.clear();
    for (const Post* post : posts_.all()) {
        index_post(*post);
    }
    changed_ = true;
}

void SearchEngine::on_event(const AppEvent& event) {
    switch (event.type) {
    case EventType::PostCreated:
    case EventType::PostRestored:
    case EventType::PostEdited:
        if (const Post* post = posts_.find(event.post_id)) {
            unindex_post(post->id());
            index_post(*post);
        }
        break;
    case EventType::PostDeleted:
        unindex_post(event.post_id);
        break;
    default:
        break;
    }
}

bool SearchEngine::is_changed() const { return changed_; }

void SearchEngine::save(const FileManager& files) {
    files.save_tags(tags_);
    changed_ = false;
}

bool SearchEngine::load(const FileManager& files) {
    try {
        std::map<std::string, std::vector<int>> loaded = files.load_tags();
        // Keep only Ids of posts that still exist.
        for (auto& entry : loaded) {
            std::vector<int>& ids = entry.second;
            ids.erase(std::remove_if(ids.begin(), ids.end(),
                                     [this](int id) { return posts_.find(id) == nullptr; }),
                      ids.end());
        }
        tags_ = loaded;
        changed_ = false;
        return true;
    } catch (const FileError&) {
        rebuild_tags();  // "rebuilt if damaged" (section 5)
        return false;
    }
}
