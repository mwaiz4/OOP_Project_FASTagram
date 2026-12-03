#include "services/UserManager.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/EventBus.h"
#include "core/FileError.h"
#include "core/PermissionError.h"
#include "core/RollNumber.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/BotAccount.h"
#include "models/RemoteAccount.h"
#include "models/FacultyAccount.h"
#include "models/FollowRequest.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"
#include "services/FileManager.h"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>

namespace {

void write_pairs(std::ostream& out, const Array<std::pair<int, int>>& pairs) {
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(pairs.size()));
    for (const auto& pair : pairs) {
        BinaryIO::write_i32(out, pair.first);
        BinaryIO::write_i32(out, pair.second);
    }
}

Array<std::pair<int, int>> read_pairs(std::istream& in) {
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count > 10000000) {
        throw std::runtime_error("Too many relations");
    }
    Array<std::pair<int, int>> pairs;
    for (std::uint32_t i = 0; i < count; ++i) {
        const int a = BinaryIO::read_i32(in);
        const int b = BinaryIO::read_i32(in);
        pairs.emplace_back(a, b);
    }
    return pairs;
}

} // namespace

UserManager::UserManager(EventBus& events)
    : events_(events), changed_(false), revision_(0) {}

UserManager::~UserManager() {
    clear();
}

void UserManager::clear() {
    for (Account* account : accounts_) {
        delete account;
    }
    for (FollowRequest* request : requests_) {
        delete request;
    }
    accounts_.clear();
    requests_.clear();
}

// ----- Accounts -----

void UserManager::check_new_username(const std::string& username) const {
    const std::string clean = Account::normalise_username(username);
    Account::validate_username(clean);
    if (is_username_taken(clean)) {
        throw ValidationError("That username is already taken");
    }
}

Account* UserManager::register_account(Account* account) {
    accounts_.push_back(account);
    mark_changed();
    AppEvent event{EventType::AccountCreated};
    event.actor_id = account->id();
    event.detail = account->badge();
    events_.publish(event);
    return account;
}

StudentAccount* UserManager::sign_up_student(const std::string& username,
                                             const std::string& display_name,
                                             const std::string& password,
                                             const std::string& roll_number) {
    check_new_username(username);
    const RollNumber roll(roll_number);  // validates the format itself
    if (is_roll_number_taken(roll)) {
        throw ValidationError("That roll number already has an account");
    }
    auto* account = new StudentAccount(username, display_name, password, roll);
    register_account(account);
    return account;
}

FacultyAccount* UserManager::sign_up_faculty(const std::string& username,
                                             const std::string& display_name,
                                             const std::string& password,
                                             const std::string& department) {
    check_new_username(username);
    auto* account = new FacultyAccount(username, display_name, password, department);
    register_account(account);
    return account;
}

SocietyAccount* UserManager::sign_up_society(const std::string& username,
                                             const std::string& display_name,
                                             const std::string& password,
                                             const std::string& description) {
    check_new_username(username);
    auto* account = new SocietyAccount(username, display_name, password, description);
    register_account(account);
    return account;
}

Account* UserManager::add(Account* account) {
    if (account == nullptr) {
        throw std::invalid_argument("Account is missing");
    }
    if (is_username_taken(account->username()) || find(account->id()) != nullptr) {
        delete account;
        throw ValidationError("That username is already taken");
    }
    return register_account(account);
}

Account* UserManager::log_in(const std::string& username, const std::string& password) {
    Account* account = find_by_username(username);
    if (account == nullptr || !account->can_sign_in() || !account->check_password(password)) {
        throw ValidationError("Wrong username or password");
    }
    if (account->upgrade_password(password)) {
        mark_changed();  // the strong hash is saved
    }
    return account;
}

Account* UserManager::find(int account_id) const {
    for (Account* account : accounts_) {
        if (account->id() == account_id) {
            return account;
        }
    }
    return nullptr;
}

Account* UserManager::require(int account_id) const {
    Account* account = find(account_id);
    if (account == nullptr) {
        throw ValidationError("That account no longer exists");
    }
    return account;
}

Account* UserManager::find_by_username(const std::string& username) const {
    const std::string clean = Account::normalise_username(username);
    for (Account* account : accounts_) {
        if (account->username() == clean) {
            return account;
        }
    }
    return nullptr;
}

const Array<Account*>& UserManager::all() const { return accounts_; }

int UserManager::ensure_remote(const std::string& remote_username, const std::string& display_name,
                               const std::string& host) {
    const std::string clean = Account::normalise_username(remote_username);
    for (Account* account : accounts_) {
        auto* remote = account->is_remote() ? static_cast<RemoteAccount*>(account) : nullptr;
        if (remote != nullptr && remote->remote_username() == clean) {
            if (remote->host() != host) {
                remote->set_host(host);
                mark_changed();
            }
            return remote->id();
        }
    }
    // A local name that cannot clash with anyone here: "<name>_lan", numbered if needed.
    std::string base = clean.substr(0, 14);
    if (base.empty() || !std::isalpha(static_cast<unsigned char>(base[0]))) {
        base = "peer";
    }
    std::string username = base + "_lan";
    for (int n = 2; find_by_username(username) != nullptr; ++n) {
        username = base + "_lan" + std::to_string(n);
    }
    std::string name = display_name.empty() ? clean : display_name;
    if (name.size() > Account::kMaxDisplayName) {
        name.resize(Account::kMaxDisplayName);
    }
    auto* account = new RemoteAccount(username, name, clean.empty() ? "peer" : clean, host);
    register_account(account);
    return account->id();
}

BotAccount* UserManager::bot() const {
    for (Account* account : accounts_) {
        if (account->is_bot()) {
            return static_cast<BotAccount*>(account);
        }
    }
    return nullptr;
}

bool UserManager::is_username_taken(const std::string& username) const {
    return find_by_username(username) != nullptr;
}

bool UserManager::is_roll_number_taken(const RollNumber& roll_number) const {
    for (const Account* account : accounts_) {
        if (account->has_roll_number(roll_number)) {  // asked of each account
            return true;
        }
    }
    return false;
}

std::string UserManager::name_of(int account_id) const {
    const Account* account = find(account_id);
    return account == nullptr ? "Deleted user" : account->display_name();
}

// ----- Profile -----

void UserManager::edit_profile(int account_id, const std::string& display_name,
                               const std::string& bio, const std::string& avatar) {
    Account* account = require(account_id);
    // Validate everything before changing anything.
    Account::validate_display_name(display_name);
    if (bio.size() > Account::kMaxBio) {
        throw ValidationError("Bio can be at most 150 characters");
    }
    account->set_display_name(display_name);
    account->set_bio(bio);
    account->set_avatar(avatar);
    mark_changed();
    AppEvent event{EventType::ProfileEdited};
    event.actor_id = account_id;
    events_.publish(event);
}

void UserManager::set_private(int account_id, bool is_private) {
    Account* account = require(account_id);
    account->set_private(is_private);
    if (!is_private) {
        for (FollowRequest* request : pending_requests_for(account_id)) {
            accept_request(request->id(), account_id);
        }
    }
    mark_changed();
}

void UserManager::record_post(int account_id, const Time& when) {
    require(account_id)->record_post(when);
    mark_changed();
}

// ----- Follow graph -----

FollowResult UserManager::follow(int follower_id, int target_id) {
    Account* follower = require(follower_id);
    Account* target = require(target_id);
    if (follower->is_following(target_id)) {
        return FollowResult::AlreadyFollowing;
    }
    if (target->is_hidden_from(follower)) {
        throw PermissionError("You cannot follow this account");
    }
    if (target->is_private()) {
        if (has_pending_request(follower_id, target_id)) {
            return FollowResult::AlreadyRequested;
        }
        requests_.push_back(new FollowRequest(follower_id, target_id, Time::now()));
        mark_changed();
        AppEvent event{EventType::FollowRequested};
        event.actor_id = follower_id;
        event.target_user_id = target_id;
        events_.publish(event);
        return FollowResult::Requested;
    }

    Account::follow(*follower, *target);
    mark_changed();
    AppEvent event{EventType::Followed};
    event.actor_id = follower_id;
    event.target_user_id = target_id;
    events_.publish(event);

    // The practice partner follows back, so a second user is always there (M6).
    if (target->is_bot() && !target->is_following(follower_id)) {
        Account::follow(*target, *follower);
        AppEvent back{EventType::Followed};
        back.actor_id = target_id;
        back.target_user_id = follower_id;
        events_.publish(back);
    }
    return FollowResult::Followed;
}

void UserManager::unfollow(int follower_id, int target_id) {
    Account* follower = require(follower_id);
    Account* target = require(target_id);
    if (!follower->is_following(target_id)) {
        return;
    }
    Account::unfollow(*follower, *target);
    mark_changed();
    AppEvent event{EventType::Unfollowed};
    event.actor_id = follower_id;
    event.target_user_id = target_id;
    events_.publish(event);
}

bool UserManager::has_pending_request(int from_id, int to_id) const {
    for (const FollowRequest* request : requests_) {
        if (request->is_pending() && request->from_id() == from_id && request->to_id() == to_id) {
            return true;
        }
    }
    return false;
}

bool UserManager::cancel_request(int from_id, int to_id) {
    for (auto it = requests_.begin(); it != requests_.end(); ++it) {
        if ((*it)->is_pending() && (*it)->from_id() == from_id && (*it)->to_id() == to_id) {
            delete *it;
            requests_.erase(it);
            mark_changed();
            return true;
        }
    }
    return false;
}

Array<FollowRequest*> UserManager::pending_requests_for(int account_id) const {
    Array<FollowRequest*> result;
    for (FollowRequest* request : requests_) {
        if (request->is_pending() && request->to_id() == account_id) {
            result.push_back(request);
        }
    }
    return result;
}

FollowRequest* UserManager::find_request(int request_id) const {
    for (FollowRequest* request : requests_) {
        if (request->id() == request_id) {
            return request;
        }
    }
    throw ValidationError("That request no longer exists");
}

void UserManager::accept_request(int request_id, int acting_id) {
    FollowRequest* request = find_request(request_id);
    if (request->to_id() != acting_id) {
        throw PermissionError("Only the account that was asked can accept");
    }
    Account* follower = require(request->from_id());
    Account* target = require(request->to_id());
    request->accept();  // Pending -> Accepted, or throws
    Account::follow(*follower, *target);
    mark_changed();
    AppEvent event{EventType::FollowAccepted};
    event.actor_id = acting_id;
    event.target_user_id = follower->id();
    events_.publish(event);
}

void UserManager::decline_request(int request_id, int acting_id) {
    FollowRequest* request = find_request(request_id);
    if (request->to_id() != acting_id) {
        throw PermissionError("Only the account that was asked can decline");
    }
    request->decline();
    mark_changed();
    AppEvent event{EventType::FollowDeclined};
    event.actor_id = acting_id;
    event.target_user_id = request->from_id();
    events_.publish(event);
}

Array<Account*> UserManager::followers_of(int account_id) const {
    Array<Account*> result;
    for (int id : require(account_id)->followers()) {
        if (Account* account = find(id)) {
            result.push_back(account);
        }
    }
    return result;
}

Array<Account*> UserManager::following_of(int account_id) const {
    Array<Account*> result;
    for (int id : require(account_id)->following()) {
        if (Account* account = find(id)) {
            result.push_back(account);
        }
    }
    return result;
}

// ----- Block, mute, restrict -----

void UserManager::block(int blocker_id, int target_id) {
    Account* blocker = require(blocker_id);
    Account* target = require(target_id);
    Account::block(*blocker, *target);  // also ends follows both ways
    cancel_request(blocker_id, target_id);
    cancel_request(target_id, blocker_id);
    mark_changed();
    AppEvent event{EventType::Blocked};
    event.actor_id = blocker_id;
    event.target_user_id = target_id;
    events_.publish(event);
}

void UserManager::unblock(int blocker_id, int target_id) {
    Account::unblock(*require(blocker_id), *require(target_id));
    mark_changed();
    AppEvent event{EventType::Unblocked};
    event.actor_id = blocker_id;
    event.target_user_id = target_id;
    events_.publish(event);
}

void UserManager::set_muted(int account_id, int target_id, bool muted) {
    require(target_id);
    require(account_id)->set_muted(target_id, muted);
    mark_changed();
}

void UserManager::set_restricted(int account_id, int target_id, bool restricted) {
    require(target_id);
    require(account_id)->set_restricted(target_id, restricted);
    mark_changed();
}

bool UserManager::can_see_content(int viewer_id, int owner_id) const {
    const Account* owner = find(owner_id);
    return owner != nullptr && owner->content_visible_to(find(viewer_id));
}

bool UserManager::are_hidden(int a_id, int b_id) const {
    const Account* a = find(a_id);
    const Account* b = find(b_id);
    return a == nullptr || b == nullptr || a->is_hidden_from(b);
}

// ----- Delete -----

void UserManager::delete_account(int account_id) {
    Account* account = require(account_id);

    // Other managers remove the posts, comments, chats, notifications and
    // memberships this account owned while it still exists.
    AppEvent event{EventType::AccountDeleted};
    event.actor_id = account_id;
    event.detail = account->username();
    events_.publish(event);

    for (Account* other : accounts_) {
        other->forget(account_id);  // other people's counts change
    }
    for (auto it = requests_.begin(); it != requests_.end();) {
        if ((*it)->from_id() == account_id || (*it)->to_id() == account_id) {
            delete *it;
            it = requests_.erase(it);
        } else {
            ++it;
        }
    }
    accounts_.erase(std::remove(accounts_.begin(), accounts_.end(), account), accounts_.end());
    delete account;
    mark_changed();
}

// ----- Files -----

int UserManager::revision() const { return revision_; }
bool UserManager::is_changed() const { return changed_; }

void UserManager::mark_changed() {
    changed_ = true;
    ++revision_;
}

void UserManager::save(const FileManager& files) {
    files.save_binary("users.dat", [this](std::ostream& out) {
        BinaryIO::write_header(out, static_cast<std::uint32_t>(accounts_.size()));
        for (const Account* account : accounts_) {
            BinaryIO::write_record(out, static_cast<std::uint8_t>(account->type()), *account);
        }
    });

    files.save_binary("follows.dat", [this](std::ostream& out) {
        Array<std::pair<int, int>> follows, blocks, mutes, restricts;
        for (const Account* account : accounts_) {
            for (int id : account->following()) follows.emplace_back(account->id(), id);
            for (int id : account->blocked()) blocks.emplace_back(account->id(), id);
            for (int id : account->muted()) mutes.emplace_back(account->id(), id);
            for (int id : account->restricted()) restricts.emplace_back(account->id(), id);
        }
        // Header count = follow relations; the other sections carry their own counts.
        BinaryIO::write_header(out, static_cast<std::uint32_t>(follows.size()));
        for (const auto& pair : follows) {
            BinaryIO::write_i32(out, pair.first);
            BinaryIO::write_i32(out, pair.second);
        }
        BinaryIO::write_u32(out, static_cast<std::uint32_t>(requests_.size()));
        for (const FollowRequest* request : requests_) {
            BinaryIO::write_record(out, 1, *request);
        }
        write_pairs(out, blocks);
        write_pairs(out, mutes);
        write_pairs(out, restricts);
    });

    files.save_users_index(accounts_);
    changed_ = false;
}

void UserManager::load(const FileManager& files) {
    Array<Account*> loaded;
    try {
        files.load_binary("users.dat", [&loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::string bytes;
                Account* account = Account::create(BinaryIO::read_record(in, bytes));
                loaded.push_back(account);
                BinaryIO::read_into(bytes, *account);
            }
        });
        for (std::size_t i = 0; i < loaded.size(); ++i) {
            for (std::size_t j = i + 1; j < loaded.size(); ++j) {
                if (loaded[i]->id() == loaded[j]->id() ||
                    loaded[i]->username() == loaded[j]->username()) {
                    throw FileError("users.dat is damaged (duplicate account)");
                }
            }
        }
    } catch (...) {
        for (Account* account : loaded) {
            delete account;
        }
        throw;
    }

    clear();
    accounts_ = loaded;
    int max_id = 0;
    for (const Account* account : accounts_) {
        max_id = std::max(max_id, account->id());
    }
    Account::set_next_id(std::max(Account::peek_next_id(), max_id + 1));

    // Relations refer to accounts by Id; a relation to a missing account is skipped.
    files.load_binary("follows.dat", [this](std::istream& in) {
        const std::uint32_t follow_count = BinaryIO::read_header(in);
        for (std::uint32_t i = 0; i < follow_count; ++i) {
            const int from = BinaryIO::read_i32(in);
            const int to = BinaryIO::read_i32(in);
            Account* a = find(from);
            Account* b = find(to);
            if (a != nullptr && b != nullptr && a != b) {
                Account::follow(*a, *b);
            }
        }
        const std::uint32_t request_count = BinaryIO::read_u32(in);
        if (request_count > 10000000) {
            throw std::runtime_error("Too many follow requests");
        }
        int max_request = 0;
        for (std::uint32_t i = 0; i < request_count; ++i) {
            std::string bytes;
            if (BinaryIO::read_record(in, bytes) != 1) {
                throw std::runtime_error("unknown follow request type tag");
            }
            auto* request = new FollowRequest();
            try {
                BinaryIO::read_into(bytes, *request);
            } catch (...) {
                delete request;
                throw;
            }
            max_request = std::max(max_request, request->id());
            requests_.push_back(request);
        }
        FollowRequest::set_next_id(std::max(FollowRequest::peek_next_id(), max_request + 1));
        for (const auto& pair : read_pairs(in)) {
            Account* a = find(pair.first);
            Account* b = find(pair.second);
            if (a != nullptr && b != nullptr && a != b) Account::block(*a, *b);
        }
        for (const auto& pair : read_pairs(in)) {
            Account* a = find(pair.first);
            if (a != nullptr && find(pair.second) != nullptr && pair.first != pair.second)
                a->set_muted(pair.second, true);
        }
        for (const auto& pair : read_pairs(in)) {
            Account* a = find(pair.first);
            if (a != nullptr && find(pair.second) != nullptr && pair.first != pair.second)
                a->set_restricted(pair.second, true);
        }
    });
    changed_ = false;
    ++revision_;
}
