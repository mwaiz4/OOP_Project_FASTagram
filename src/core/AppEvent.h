#pragma once

#include <string>

// Everything one module announces to the others. Interaction raises events;
// notifications, the activity log and the search index listen (section 7).
enum class EventType {
    AccountCreated,
    AccountDeleted,
    LoggedIn,
    LoggedOut,
    ProfileEdited,
    ProfileExported,
    PostCreated,
    PostEdited,
    PostDeleted,
    PostRestored,
    PostLiked,
    PollVoted,
    ItemClaimed,
    CommentAdded,
    ReplyAdded,
    CommentDeleted,
    CommentLiked,
    Followed,
    Unfollowed,
    FollowRequested,
    FollowAccepted,
    FollowDeclined,
    Blocked,
    Unblocked,
    NoticePublished,
    MessageSent,
    GroupJoined,
    GroupLeft,
    GroupDeleted,
    ThemeChanged,
    UnreadChanged,   // a person's unread notification count changed (F6)
    PostReported,      // a post entered the Admin report queue (I5)
    NotificationAdded, // a notification was added; detail is its sentence (B9)
    ChatSeen           // someone read the new messages of a chat (M3, B2)
};

// Records refer to each other by Id, so an event carries Ids, never pointers.
struct AppEvent {
    explicit AppEvent(EventType event_type);

    EventType type;
    int actor_id = 0;        // who did it
    int target_user_id = 0;  // who it was done to (owner of the post, followed user...)
    int post_id = 0;
    int comment_id = 0;
    int chat_id = 0;
    int group_id = 0;
    int message_id = 0;
    int count = 0;           // a number that goes with the event (unread count)
    std::string detail;      // short text: a comment, a reply flag, a tag...

    static const char* name(EventType type);
};
