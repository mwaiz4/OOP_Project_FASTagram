#include "models/FollowAcceptedNotification.h"

FollowAcceptedNotification::FollowAcceptedNotification() = default;

FollowAcceptedNotification::FollowAcceptedNotification(int recipient_id, int actor_id,
                                                       const Time& created)
    : Notification(recipient_id, actor_id, created) {}

NotificationKind FollowAcceptedNotification::kind() const {
    return NotificationKind::FollowAccepted;
}

std::string FollowAcceptedNotification::describe(const std::string& actor_name) const {
    return actor_name + " accepted your follow request";
}

NotificationTarget FollowAcceptedNotification::target() const {
    return NotificationTarget{NotificationTarget::Kind::Profile, actor_id()};
}
