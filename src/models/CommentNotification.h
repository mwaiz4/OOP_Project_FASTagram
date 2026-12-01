#pragma once

#include "models/PostNotification.h"

// A comment on your post, or a reply to your comment.
class CommentNotification : public PostNotification {
public:
    CommentNotification();
    CommentNotification(int recipient_id, int actor_id, const Time& created, int post_id,
                        const std::string& snippet, bool is_reply);

    const std::string& snippet() const;
    bool is_reply() const;

    NotificationKind kind() const override;
    std::string describe(const std::string& actor_name) const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string snippet_;
    bool reply_;
};
