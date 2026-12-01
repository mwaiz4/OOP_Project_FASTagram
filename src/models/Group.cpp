#include "models/Group.h"

#include "core/BinaryIO.h"
#include "core/PermissionError.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

#include <algorithm>
#include <stdexcept>

int Group::next_id_ = 1;

Group::Group()
    : id_(0), kind_(GroupKind::Study), owner_id_(0), account_id_(0) {}

Group::Group(GroupKind kind, const std::string& name, const std::string& description,
             int owner_id, int account_id)
    : id_(0), kind_(kind), owner_id_(owner_id), account_id_(account_id) {
    if (owner_id <= 0) {
        throw ValidationError("A group needs an owner");
    }
    set_name(name);
    set_description(description);
    members_.push_back(Member{owner_id, GroupRole(GroupRole::Kind::Owner)});
    id_ = next_id_++;
}

void Group::set_next_id(int next_id) { next_id_ = next_id < 1 ? 1 : next_id; }
int Group::peek_next_id() { return next_id_; }

int Group::id() const { return id_; }
GroupKind Group::kind() const { return kind_; }
const std::string& Group::name() const { return name_; }
const std::string& Group::description() const { return description_; }
int Group::owner_id() const { return owner_id_; }
int Group::account_id() const { return account_id_; }

void Group::set_name(const std::string& name) {
    const std::string clean = TextParser::trim(name);
    if (clean.empty() || clean.size() > kMaxName) {
        throw ValidationError("Group name must be 1 to 40 characters");
    }
    name_ = clean;
}

void Group::set_description(const std::string& description) {
    const std::string clean = TextParser::trim(description);
    if (clean.size() > kMaxDescription) {
        throw ValidationError("Description can be at most 150 characters");
    }
    description_ = clean;
}

Group::Member* Group::find_member(int user_id) {
    for (Member& member : members_) {
        if (member.user_id == user_id) {
            return &member;
        }
    }
    return nullptr;
}

GroupRole Group::role_of(int user_id) const {
    for (const Member& member : members_) {
        if (member.user_id == user_id) {
            return member.role;
        }
    }
    return GroupRole();
}

bool Group::is_member(int user_id) const { return role_of(user_id).can_view(); }
int Group::member_count() const { return static_cast<int>(members_.size()); }
const std::vector<Group::Member>& Group::members() const { return members_; }

std::vector<int> Group::member_ids() const {
    std::vector<int> ids;
    for (const Member& member : members_) {
        ids.push_back(member.user_id);
    }
    return ids;
}

std::vector<int> Group::ids_with_role(GroupRole::Kind kind) const {
    std::vector<int> ids;
    for (const Member& member : members_) {
        if (member.role.kind() == kind) {
            ids.push_back(member.user_id);
        }
    }
    return ids;
}

void Group::join(int user_id) {
    if (kind_ != GroupKind::Society) {
        throw PermissionError("Study groups are private; ask a moderator to add you");
    }
    if (user_id <= 0) {
        throw ValidationError("Invalid user");
    }
    if (!is_member(user_id)) {
        members_.push_back(Member{user_id, GroupRole(GroupRole::Kind::Member)});
    }
}

void Group::add_member(int requester_id, int user_id) {
    if (!role_of(requester_id).can_add_members()) {
        throw PermissionError("Only moderators and the owner can add members");
    }
    if (user_id <= 0) {
        throw ValidationError("Invalid user");
    }
    if (is_member(user_id)) {
        throw ValidationError("Already a member");
    }
    members_.push_back(Member{user_id, GroupRole(GroupRole::Kind::Member)});
}

void Group::leave(int user_id) {
    if (user_id == owner_id_) {
        throw PermissionError("The owner cannot leave the group");
    }
    members_.erase(std::remove_if(members_.begin(), members_.end(),
                                  [user_id](const Member& m) { return m.user_id == user_id; }),
                   members_.end());
}

void Group::remove_member(int requester_id, int user_id) {
    const GroupRole requester = role_of(requester_id);
    const GroupRole target = role_of(user_id);
    if (!requester.can_add_members() || user_id == owner_id_ ||
        (target.kind() == GroupRole::Kind::Moderator && !requester.can_change_roles())) {
        throw PermissionError("You cannot remove this member");
    }
    leave(user_id);
}

void Group::set_role(int requester_id, int user_id, GroupRole::Kind kind) {
    if (!role_of(requester_id).can_change_roles()) {
        throw PermissionError("Only the owner can change roles");
    }
    if (user_id == owner_id_ || kind == GroupRole::Kind::Owner || kind == GroupRole::Kind::None) {
        throw ValidationError("That role change is not allowed");
    }
    Member* member = find_member(user_id);
    if (member == nullptr) {
        throw ValidationError("Not a member");
    }
    member->role = GroupRole(kind);
}

void Group::forget(int user_id) {
    members_.erase(std::remove_if(members_.begin(), members_.end(),
                                  [user_id](const Member& m) { return m.user_id == user_id; }),
                   members_.end());
}

void Group::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_u8(out, static_cast<std::uint8_t>(kind_));
    BinaryIO::write_string(out, name_);
    BinaryIO::write_string(out, description_);
    BinaryIO::write_i32(out, owner_id_);
    BinaryIO::write_i32(out, account_id_);
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(members_.size()));
    for (const Member& member : members_) {
        BinaryIO::write_i32(out, member.user_id);
        BinaryIO::write_u8(out, static_cast<std::uint8_t>(member.role.kind()));
    }
}

void Group::read(std::istream& in) {
    id_ = BinaryIO::read_i32(in);
    const std::uint8_t kind = BinaryIO::read_u8(in);
    if (kind != 1 && kind != 2) {
        throw std::runtime_error("Damaged group record");
    }
    kind_ = static_cast<GroupKind>(kind);
    set_name(BinaryIO::read_string(in));
    set_description(BinaryIO::read_string(in));
    owner_id_ = BinaryIO::read_i32(in);
    account_id_ = BinaryIO::read_i32(in);
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (id_ <= 0 || owner_id_ <= 0 || count > 100000) {
        throw std::runtime_error("Damaged group record");
    }
    members_.clear();
    for (std::uint32_t i = 0; i < count; ++i) {
        const int user_id = BinaryIO::read_i32(in);
        const std::uint8_t role = BinaryIO::read_u8(in);
        if (user_id <= 0 || role < 1 || role > 3) {
            throw std::runtime_error("Damaged group member");
        }
        members_.push_back(Member{user_id, GroupRole(static_cast<GroupRole::Kind>(role))});
    }
}
