#pragma once

#include "models/PostNotification.h"

class LikeNotification : public PostNotification {
public:
    LikeNotification();
    LikeNotification(int recipient_id, int actor_id, const Time& created, int post_id);

    NotificationKind kind() const override;
    std::string describe(const std::string& actor_name) const override;
};
