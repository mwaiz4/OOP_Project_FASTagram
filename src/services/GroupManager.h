#pragma once

#include "core/EventListener.h"
#include "models/GroupRole.h"

#include <string>
#include <vector>

class EventBus;
class FileManager;
class Group;
class UserManager;

// Owns every society member list and study group (X5, X6). A society gets
// its group automatically when the society account is created. Saved to
// groups.dat.
class GroupManager : public EventListener {
public:
    GroupManager(UserManager& users, EventBus& events);
    ~GroupManager() override;

    GroupManager(const GroupManager&) = delete;
    GroupManager& operator=(const GroupManager&) = delete;

    Group* find(int group_id) const;
    Group* society_group(int society_account_id) const;
    Group* ensure_society_group(int society_account_id);
    std::vector<Group*> societies() const;
    std::vector<Group*> study_groups_for(int account_id) const;

    Group* create_study_group(int owner_id, const std::string& name, const std::string& description);
    void join(int group_id, int account_id);
    void leave(int group_id, int account_id);
    void add_member(int group_id, int requester_id, const std::string& username);
    void remove_member(int group_id, int requester_id, int account_id);
    void set_role(int group_id, int requester_id, int account_id, GroupRole::Kind role);
    void delete_group(int group_id, int requester_id);

    void on_event(const AppEvent& event) override;

    int revision() const;
    bool is_changed() const;
    void mark_changed();
    void save(const FileManager& files);
    void load(const FileManager& files);

private:
    Group* require(int group_id) const;
    void erase_group(Group* group);
    void clear();

    UserManager& users_;
    EventBus& events_;
    std::vector<Group*> groups_;  // owned
    bool changed_;
    int revision_;
};
