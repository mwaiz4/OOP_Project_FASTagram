#include "services/GroupManager.h"

#include "core/BinaryIO.h"
#include "core/EventBus.h"
#include "core/PermissionError.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/Group.h"
#include "services/FileManager.h"
#include "services/UserManager.h"

#include <algorithm>
#include <istream>
#include <ostream>

GroupManager::GroupManager(UserManager& users, EventBus& events)
    : users_(users), events_(events), changed_(false), revision_(0) {}

GroupManager::~GroupManager() {
    clear();
}

void GroupManager::clear() {
    for (Group* group : groups_) {
        delete group;
    }
    groups_.clear();
}

Group* GroupManager::find(int group_id) const {
    for (Group* group : groups_) {
        if (group->id() == group_id) {
            return group;
        }
    }
    return nullptr;
}

Group* GroupManager::require(int group_id) const {
    Group* group = find(group_id);
    if (group == nullptr) {
        throw ValidationError("That group no longer exists");
    }
    return group;
}

Group* GroupManager::society_group(int society_account_id) const {
    for (Group* group : groups_) {
        if (group->kind() == GroupKind::Society && group->account_id() == society_account_id) {
            return group;
        }
    }
    return nullptr;
}

Group* GroupManager::ensure_society_group(int society_account_id) {
    if (Group* existing = society_group(society_account_id)) {
        return existing;
    }
    const Account* society = users_.find(society_account_id);
    if (society == nullptr || society->type() != AccountType::Society) {
        throw ValidationError("That is not a society account");
    }
    auto* group = new Group(GroupKind::Society, society->display_name(), "", society_account_id,
                            society_account_id);
    groups_.push_back(group);
    mark_changed();
    return group;
}

std::vector<Group*> GroupManager::societies() const {
    std::vector<Group*> result;
    for (Group* group : groups_) {
        if (group->kind() == GroupKind::Society) {
            result.push_back(group);
        }
    }
    return result;
}

std::vector<Group*> GroupManager::study_groups_for(int account_id) const {
    std::vector<Group*> result;
    for (Group* group : groups_) {
        if (group->kind() == GroupKind::Study && group->is_member(account_id)) {
            result.push_back(group);
        }
    }
    return result;
}

Group* GroupManager::create_study_group(int owner_id, const std::string& name,
                                        const std::string& description) {
    if (users_.find(owner_id) == nullptr) {
        throw ValidationError("You need to be signed in");
    }
    auto* group = new Group(GroupKind::Study, name, description, owner_id);
    groups_.push_back(group);
    mark_changed();
    return group;
}

void GroupManager::join(int group_id, int account_id) {
    Group* group = require(group_id);
    group->join(account_id);
    mark_changed();
    AppEvent event{EventType::GroupJoined};
    event.actor_id = account_id;
    event.group_id = group_id;
    events_.publish(event);
}

void GroupManager::leave(int group_id, int account_id) {
    require(group_id)->leave(account_id);
    mark_changed();
    AppEvent event{EventType::GroupLeft};
    event.actor_id = account_id;
    event.group_id = group_id;
    events_.publish(event);
}

void GroupManager::add_member(int group_id, int requester_id, const std::string& username) {
    Group* group = require(group_id);
    const Account* account = users_.find_by_username(username);
    if (account == nullptr) {
        throw ValidationError("No account is called @" + Account::normalise_username(username));
    }
    if (users_.are_hidden(requester_id, account->id())) {
        throw PermissionError("You cannot add this account");
    }
    group->add_member(requester_id, account->id());
    mark_changed();
    AppEvent event{EventType::GroupJoined};
    event.actor_id = account->id();
    event.group_id = group_id;
    events_.publish(event);
}

void GroupManager::remove_member(int group_id, int requester_id, int account_id) {
    require(group_id)->remove_member(requester_id, account_id);
    mark_changed();
}

void GroupManager::set_role(int group_id, int requester_id, int account_id, GroupRole::Kind role) {
    require(group_id)->set_role(requester_id, account_id, role);
    mark_changed();
}

void GroupManager::delete_group(int group_id, int requester_id) {
    Group* group = require(group_id);
    if (group->kind() != GroupKind::Study || group->owner_id() != requester_id) {
        throw PermissionError("Only the owner can delete a study group");
    }
    erase_group(group);
}

void GroupManager::erase_group(Group* group) {
    const int id = group->id();
    groups_.erase(std::remove(groups_.begin(), groups_.end(), group), groups_.end());
    delete group;
    mark_changed();
    AppEvent event{EventType::GroupDeleted};
    event.group_id = id;
    events_.publish(event);  // the post manager removes the group's posts
}

void GroupManager::on_event(const AppEvent& event) {
    if (event.type == EventType::AccountCreated) {
        const Account* account = users_.find(event.actor_id);
        if (account != nullptr && account->type() == AccountType::Society) {
            ensure_society_group(account->id());
        }
    } else if (event.type == EventType::AccountDeleted) {
        std::vector<Group*> owned;
        for (Group* group : groups_) {
            if (group->owner_id() == event.actor_id || group->account_id() == event.actor_id) {
                owned.push_back(group);
            } else {
                group->forget(event.actor_id);  // memberships go with the account
            }
        }
        for (Group* group : owned) {
            erase_group(group);
        }
        mark_changed();
    }
}

int GroupManager::revision() const { return revision_; }
bool GroupManager::is_changed() const { return changed_; }

void GroupManager::mark_changed() {
    changed_ = true;
    ++revision_;
}

void GroupManager::save(const FileManager& files) {
    files.save_binary("groups.dat", [this](std::ostream& out) {
        BinaryIO::write_header(out, static_cast<std::uint32_t>(groups_.size()));
        for (const Group* group : groups_) {
            BinaryIO::write_record(out, static_cast<std::uint8_t>(group->kind()), *group);
        }
    });
    changed_ = false;
}

void GroupManager::load(const FileManager& files) {
    std::vector<Group*> loaded;
    try {
        files.load_binary("groups.dat", [&loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::string bytes;
                const std::uint8_t tag = BinaryIO::read_record(in, bytes);
                if (tag != 1 && tag != 2) {
                    throw std::runtime_error("unknown group type tag");
                }
                auto* group = new Group();
                loaded.push_back(group);
                BinaryIO::read_into(bytes, *group);
            }
        });
    } catch (...) {
        for (Group* group : loaded) {
            delete group;
        }
        throw;
    }
    clear();
    groups_ = loaded;
    int max_id = 0;
    for (const Group* group : groups_) {
        max_id = std::max(max_id, group->id());
    }
    Group::set_next_id(std::max(Group::peek_next_id(), max_id + 1));
    changed_ = false;
    ++revision_;
}
