#pragma once

#include "models/Notification.h"

// Shared base for notifications about one post: it stores the post Id and
// sends the click to that post.
class PostNotification : public Notification {
public:
    PostNotification();
    PostNotification(int recipient_id, int actor_id, const Time& created, int post_id);

    int post_id() const override;
    NotificationTarget target() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int post_id_;
};
