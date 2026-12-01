#include "models/FollowRequestNotification.h"

FollowRequestNotification::FollowRequestNotification() = default;

FollowRequestNotification::FollowRequestNotification(int recipient_id, int actor_id,
                                                     const Time& created)
    : Notification(recipient_id, actor_id, created) {}

NotificationKind FollowRequestNotification::kind() const {
    return NotificationKind::FollowRequest;
}

std::string FollowRequestNotification::describe(const std::string& actor_name) const {
    return actor_name + " asked to follow you";
}

NotificationTarget FollowRequestNotification::target() const {
    return NotificationTarget{NotificationTarget::Kind::FollowRequests, 0};
}
