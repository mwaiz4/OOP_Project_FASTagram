#include "services/SearchEngine.h"

#include "core/FileError.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "models/Account.h"
#include "models/Post.h"
#include "services/FileManager.h"
#include "services/NewestFirstOrder.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

#include <algorithm>

SearchEngine::SearchEngine(UserManager& users, PostManager& posts)
    : users_(users), posts_(posts), changed_(false) {}

Match SearchEngine::match_person(const SearchTerm& term, const Account& account) {
    if (term.empty()) {
        return Match();
    }
    // A roll number matches exactly, through RollNumber's == (X1).
    if (RollNumber::is_valid(term.text()) && account.has_roll_number(RollNumber(term.text()))) {
        return Match(Match::Strength::Exact);
    }
    return Match::best(term.match(account.username()), term.match(account.display_name()));
}

Array<Account*> SearchEngine::find_people(const std::string& text, int viewer_id) const {
    const SearchTerm term(text);
    Array<Account*> results;
    if (term.empty()) {
        return results;
    }
    Array<std::pair<Match, Account*>> found;
    const Account* viewer = users_.find(viewer_id);
    for (Account* account : users_.all()) {
        if (account->is_hidden_from(viewer)) {
            continue;  // blocked people never appear in search
        }
        const Match match = match_person(term, *account);
        if (match.found()) {
            found.emplace_back(match, account);
        }
    }
    // Stronger match first (Match's >), then alphabetical by username.
    std::sort(found.begin(), found.end(), [](const std::pair<Match, Account*>& a, const std::pair<Match, Account*>& b) {
        if (a.first != b.first) {
            return a.first > b.first;
        }
        return a.second->username() < b.second->username();
    });
    for (const auto& entry : found) {
        results.push_back(entry.second);
    }
    return results;
}

Array<Post*> SearchEngine::find_posts(const std::string& text, int viewer_id) const {
    const SearchTerm term(text);
    Array<Post*> results;
    if (term.empty()) {
        return results;
    }
    for (Post* post : posts_.all()) {
        if (posts_.can_view(*post, viewer_id) && term == post->search_text()) {
            results.push_back(post);
        }
    }
    const NewestFirstOrder newest;
    std::sort(results.begin(), results.end(),
              [&newest](const Post* a, const Post* b) { return newest(a, b); });
    return results;
}

Array<std::string> SearchEngine::find_tags(const std::string& text) const {
    const SearchTerm term(text);
    Array<std::string> results;
    if (term.empty()) {
        return results;
    }
    for (const auto& entry : tags_) {
        if (!entry.second.empty() && term == entry.first) {
            results.push_back(entry.first);
        }
    }
    return results;
}

Array<Post*> SearchEngine::posts_with_tag(const std::string& tag, int viewer_id) const {
    Array<Post*> results;
    const auto found = tags_.find(SearchTerm(tag).text());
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

Array<std::pair<std::string, int>> SearchEngine::top_tags(std::size_t count) const {
    Array<std::pair<std::string, int>> result;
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
        Array<int>& ids = tags_[tag];
        if (std::find(ids.begin(), ids.end(), post.id()) == ids.end()) {
            ids.push_back(post.id());
        }
    }
    changed_ = true;
}

void SearchEngine::unindex_post(int post_id) {
    for (auto it = tags_.begin(); it != tags_.end();) {
        Array<int>& ids = it->second;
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
    case EventType::AccountDeleted:
        if (recent_.erase(event.actor_id) > 0) {
            changed_ = true;
        }
        break;
    default:
        break;
    }
}

bool SearchEngine::is_changed() const { return changed_; }

void SearchEngine::remember(int account_id, const std::string& typed) {
    recent_[account_id].add(SearchTerm(typed));
    changed_ = true;
}

const RecentSearches& SearchEngine::recent(int account_id) const {
    static const RecentSearches kNone;
    const auto found = recent_.find(account_id);
    return found == recent_.end() ? kNone : found->second;
}

void SearchEngine::forget_recent(int account_id, std::size_t index) {
    const auto found = recent_.find(account_id);
    if (found != recent_.end()) {
        found->second.remove(index);
        changed_ = true;
    }
}

void SearchEngine::clear_recent(int account_id) {
    if (recent_.erase(account_id) > 0) {
        changed_ = true;
    }
}

void SearchEngine::save(const FileManager& files) {
    files.save_tags(tags_);
    files.save_recent_searches(recent_);
    changed_ = false;
}

bool SearchEngine::load(const FileManager& files) {
    try {
        recent_ = files.load_recent_searches();
    } catch (const FileError&) {
        recent_.clear();  // a damaged history simply starts again
    }
    try {
        std::map<std::string, Array<int>> loaded = files.load_tags();
        // Keep only Ids of posts that still exist.
        for (auto& entry : loaded) {
            Array<int>& ids = entry.second;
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
