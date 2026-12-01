#pragma once

#include <cstdint>
#include <string>

// A member's role in a society or study group (X6). The permissions travel
// with the role, so a group feed asks the role what is allowed and never asks
// who the user is.
class GroupRole {
public:
    enum class Kind : std::uint8_t { None = 0, Member = 1, Moderator = 2, Owner = 3 };

    GroupRole(Kind kind = Kind::None);  // NOLINT: implicit on purpose

    Kind kind() const;
    std::string label() const;

    bool can_view() const;            // members and above
    bool can_post() const;            // members and above
    bool can_delete_any_post() const; // moderators and owners
    bool can_add_members() const;     // moderators and owners
    bool can_change_roles() const;    // owners only

    friend bool operator==(const GroupRole& lhs, const GroupRole& rhs);
    friend bool operator!=(const GroupRole& lhs, const GroupRole& rhs);

private:
    Kind kind_;
};
