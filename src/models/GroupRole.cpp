#include "models/GroupRole.h"

GroupRole::GroupRole(Kind kind)
    : kind_(kind) {}

GroupRole::Kind GroupRole::kind() const { return kind_; }

std::string GroupRole::label() const {
    switch (kind_) {
    case Kind::None: return "Not a member";
    case Kind::Member: return "Member";
    case Kind::Moderator: return "Moderator";
    case Kind::Owner: return "Owner";
    }
    return "";
}

bool GroupRole::can_view() const { return kind_ != Kind::None; }
bool GroupRole::can_post() const { return kind_ != Kind::None; }
bool GroupRole::can_delete_any_post() const { return kind_ == Kind::Moderator || kind_ == Kind::Owner; }
bool GroupRole::can_add_members() const { return kind_ == Kind::Moderator || kind_ == Kind::Owner; }
bool GroupRole::can_change_roles() const { return kind_ == Kind::Owner; }

bool operator==(const GroupRole& lhs, const GroupRole& rhs) { return lhs.kind_ == rhs.kind_; }
bool operator!=(const GroupRole& lhs, const GroupRole& rhs) { return !(lhs == rhs); }
