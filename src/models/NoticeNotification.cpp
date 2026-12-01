#include "models/NoticeNotification.h"

#include "core/BinaryIO.h"

NoticeNotification::NoticeNotification() = default;

NoticeNotification::NoticeNotification(int recipient_id, int actor_id, const Time& created,
                                       int post_id, const std::string& title)
    : PostNotification(recipient_id, actor_id, created, post_id), title_(title) {}

NotificationKind NoticeNotification::kind() const { return NotificationKind::Notice; }

std::string NoticeNotification::describe(const std::string& actor_name) const {
    return "Notice from " + actor_name + ": " + title_;
}

void NoticeNotification::write(std::ostream& out) const {
    PostNotification::write(out);
    BinaryIO::write_string(out, title_);
}

void NoticeNotification::read(std::istream& in) {
    PostNotification::read(in);
    title_ = BinaryIO::read_string(in);
}
