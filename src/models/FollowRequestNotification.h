#pragma once

#include "models/Notification.h"

// Someone asked to follow your private account. Clicking opens the requests.
class FollowRequestNotification : public Notification {
public:
    FollowRequestNotification();
    FollowRequestNotification(int recipient_id, int actor_id, const Time& created);

    NotificationKind kind() const override;
    std::string describe(const std::string& actor_name) const override;
    NotificationTarget target() const override;
};
