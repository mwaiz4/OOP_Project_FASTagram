#include "models/LikeNotification.h"

LikeNotification::LikeNotification() = default;

LikeNotification::LikeNotification(int recipient_id, int actor_id, const Time& created,
                                   int post_id)
    : PostNotification(recipient_id, actor_id, created, post_id) {}

NotificationKind LikeNotification::kind() const { return NotificationKind::Like; }

std::string LikeNotification::describe(const std::string& actor_name) const {
    return actor_name + " liked your post";
}
