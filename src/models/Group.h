#pragma once

#include "core/Serializable.h"
#include "models/GroupRole.h"

#include <cstdint>
#include <string>
#include <vector>

enum class GroupKind : std::uint8_t { Society = 1, Study = 2 };

// A society's member list (X5) or a private study group (X6). Members are held
// by Id with their role (aggregation): the group never owns or copies the
// accounts. Stored in groups.dat.
class Group : public Serializable {
public:
    struct Member {
        int user_id;
        GroupRole role;
    };

    static constexpr std::size_t kMaxName = 40;
    static constexpr std::size_t kMaxDescription = 150;

    Group();
    // account_id is the society account for a society group, 0 for study groups.
    Group(GroupKind kind, const std::string& name, const std::string& description,
          int owner_id, int account_id = 0);

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    GroupKind kind() const;
    const std::string& name() const;
    const std::string& description() const;
    int owner_id() const;
    int account_id() const;

    void set_name(const std::string& name);
    void set_description(const std::string& description);

    GroupRole role_of(int user_id) const;
    bool is_member(int user_id) const;
    int member_count() const;
    std::vector<int> member_ids() const;
    std::vector<int> ids_with_role(GroupRole::Kind kind) const;
    const std::vector<Member>& members() const;

    // Societies are open: anyone may join or leave.
    void join(int user_id);
    // Study groups are private: a moderator or the owner adds people.
    void add_member(int requester_id, int user_id);
    void leave(int user_id);                                   // the owner cannot leave
    void remove_member(int requester_id, int user_id);
    void set_role(int requester_id, int user_id, GroupRole::Kind kind);
    void forget(int user_id);                                  // account deleted

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    Member* find_member(int user_id);

    int id_;
    GroupKind kind_;
    std::string name_;
    std::string description_;
    int owner_id_;
    int account_id_;
    std::vector<Member> members_;
    static int next_id_;
};
