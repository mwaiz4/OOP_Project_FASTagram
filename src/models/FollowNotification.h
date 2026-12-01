#pragma once

#include "models/Notification.h"

// Someone started following you. Clicking opens their profile.
class FollowNotification : public Notification {
public:
    FollowNotification();
    FollowNotification(int recipient_id, int actor_id, const Time& created);

    NotificationKind kind() const override;
    std::string describe(const std::string& actor_name) const override;
    NotificationTarget target() const override;
};
