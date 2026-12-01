#include "models/NotificationFactory.h"

#include "models/CommentNotification.h"
#include "models/FollowAcceptedNotification.h"
#include "models/FollowNotification.h"
#include "models/FollowRequestNotification.h"
#include "models/LikeNotification.h"
#include "models/NoticeNotification.h"

#include <stdexcept>
#include <string>

Notification* NotificationFactory::create(std::uint8_t type_tag) {
    switch (static_cast<NotificationKind>(type_tag)) {
    case NotificationKind::Like: return new LikeNotification();
    case NotificationKind::Comment: return new CommentNotification();
    case NotificationKind::Follow: return new FollowNotification();
    case NotificationKind::FollowRequest: return new FollowRequestNotification();
    case NotificationKind::FollowAccepted: return new FollowAcceptedNotification();
    case NotificationKind::Notice: return new NoticeNotification();
    }
    throw std::runtime_error("Unknown notification type tag " + std::to_string(type_tag));
}
