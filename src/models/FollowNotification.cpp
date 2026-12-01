#include "models/FollowNotification.h"

FollowNotification::FollowNotification() = default;

FollowNotification::FollowNotification(int recipient_id, int actor_id, const Time& created)
    : Notification(recipient_id, actor_id, created) {}

NotificationKind FollowNotification::kind() const { return NotificationKind::Follow; }

std::string FollowNotification::describe(const std::string& actor_name) const {
    return actor_name + " started following you";
}

NotificationTarget FollowNotification::target() const {
    return NotificationTarget{NotificationTarget::Kind::Profile, actor_id()};
}
