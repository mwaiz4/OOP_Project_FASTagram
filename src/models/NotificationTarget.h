#pragma once

// Where a notification leads when it is clicked (N1).
struct NotificationTarget {
    enum class Kind { None, Post, Profile, Chat, FollowRequests, CampusBoard };
    Kind kind = Kind::None;
    int id = 0;
};
