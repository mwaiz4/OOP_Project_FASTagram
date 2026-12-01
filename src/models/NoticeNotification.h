#pragma once

#include "models/PostNotification.h"

// A new official notice was published (X2). Clicking opens the notice.
class NoticeNotification : public PostNotification {
public:
    NoticeNotification();
    NoticeNotification(int recipient_id, int actor_id, const Time& created, int post_id,
                       const std::string& title);

    NotificationKind kind() const override;
    std::string describe(const std::string& actor_name) const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string title_;
};
