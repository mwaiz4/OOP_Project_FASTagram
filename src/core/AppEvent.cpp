#include "core/AppEvent.h"

AppEvent::AppEvent(EventType event_type)
    : type(event_type) {}

const char* AppEvent::name(EventType type) {
    switch (type) {
    case EventType::AccountCreated: return "ACCOUNT_CREATED";
    case EventType::AccountDeleted: return "ACCOUNT_DELETED";
    case EventType::LoggedIn: return "LOGIN";
    case EventType::LoggedOut: return "LOGOUT";
    case EventType::ProfileEdited: return "PROFILE_EDITED";
    case EventType::ProfileExported: return "PROFILE_EXPORTED";
    case EventType::PostCreated: return "POST_CREATED";
    case EventType::PostEdited: return "POST_EDITED";
    case EventType::PostDeleted: return "POST_DELETED";
    case EventType::PostRestored: return "POST_RESTORED";
    case EventType::PostLiked: return "POST_LIKED";
    case EventType::PollVoted: return "POLL_VOTED";
    case EventType::ItemClaimed: return "ITEM_CLAIMED";
    case EventType::CommentAdded: return "COMMENT_ADDED";
    case EventType::ReplyAdded: return "REPLY_ADDED";
    case EventType::CommentDeleted: return "COMMENT_DELETED";
    case EventType::CommentLiked: return "COMMENT_LIKED";
    case EventType::Followed: return "FOLLOWED";
    case EventType::Unfollowed: return "UNFOLLOWED";
    case EventType::FollowRequested: return "FOLLOW_REQUESTED";
    case EventType::FollowAccepted: return "FOLLOW_ACCEPTED";
    case EventType::FollowDeclined: return "FOLLOW_DECLINED";
    case EventType::Blocked: return "BLOCKED";
    case EventType::Unblocked: return "UNBLOCKED";
    case EventType::NoticePublished: return "NOTICE_PUBLISHED";
    case EventType::MessageSent: return "MESSAGE_SENT";
    case EventType::GroupJoined: return "GROUP_JOINED";
    case EventType::GroupLeft: return "GROUP_LEFT";
    case EventType::GroupDeleted: return "GROUP_DELETED";
    case EventType::ThemeChanged: return "THEME_CHANGED";
    case EventType::UnreadChanged: return "UNREAD_CHANGED";
    case EventType::PostReported: return "POST_REPORTED";
    case EventType::NotificationAdded: return "NOTIFICATION_ADDED";
    case EventType::ChatSeen: return "CHAT_SEEN";
    }
    return "UNKNOWN";
}
