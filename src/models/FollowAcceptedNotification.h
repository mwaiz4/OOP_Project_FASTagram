#pragma once

#include "models/Notification.h"

// A private account accepted your follow request (R6).
class FollowAcceptedNotification : public Notification {
public:
    FollowAcceptedNotification();
    FollowAcceptedNotification(int recipient_id, int actor_id, const Time& created);

    NotificationKind kind() const override;
    std::string describe(const std::string& actor_name) const override;
    NotificationTarget target() const override;
};
