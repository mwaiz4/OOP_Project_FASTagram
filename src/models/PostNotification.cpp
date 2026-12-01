#include "models/PostNotification.h"

#include "core/BinaryIO.h"

#include <stdexcept>

PostNotification::PostNotification()
    : post_id_(0) {}

PostNotification::PostNotification(int recipient_id, int actor_id, const Time& created,
                                   int post_id)
    : Notification(recipient_id, actor_id, created), post_id_(post_id) {
    if (post_id <= 0) {
        throw std::invalid_argument("Notification needs a post");
    }
}

int PostNotification::post_id() const { return post_id_; }

NotificationTarget PostNotification::target() const {
    return NotificationTarget{NotificationTarget::Kind::Post, post_id_};
}

void PostNotification::write(std::ostream& out) const {
    Notification::write(out);
    BinaryIO::write_i32(out, post_id_);
}

void PostNotification::read(std::istream& in) {
    Notification::read(in);
    post_id_ = BinaryIO::read_i32(in);
    if (post_id_ <= 0) {
        throw std::runtime_error("Damaged notification record");
    }
}
