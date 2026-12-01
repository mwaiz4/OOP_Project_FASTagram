#include "models/Notification.h"

#include "core/BinaryIO.h"
#include "models/CommentNotification.h"
#include "models/FollowAcceptedNotification.h"
#include "models/FollowNotification.h"
#include "models/FollowRequestNotification.h"
#include "models/LikeNotification.h"
#include "models/NoticeNotification.h"

#include <stdexcept>
#include <string>

int Notification::next_id_ = 1;

Notification::Notification()
    : id_(0), recipient_id_(0), actor_id_(0), created_(0), read_(false) {}

Notification::Notification(int recipient_id, int actor_id, const Time& created)
    : id_(0), recipient_id_(recipient_id), actor_id_(actor_id), created_(created), read_(false) {
    if (recipient_id <= 0 || actor_id <= 0) {
        throw std::invalid_argument("A notification needs a recipient and an actor");
    }
    id_ = next_id_++;
}

Notification::~Notification() = default;

void Notification::set_next_id(int next_id) { next_id_ = next_id < 1 ? 1 : next_id; }
int Notification::peek_next_id() { return next_id_; }

int Notification::id() const { return id_; }
int Notification::recipient_id() const { return recipient_id_; }
int Notification::actor_id() const { return actor_id_; }
const Time& Notification::created() const { return created_; }
bool Notification::is_read() const { return read_; }

bool Notification::mark_read() {
    const bool was_unread = !read_;
    read_ = true;
    return was_unread;
}

int Notification::post_id() const { return 0; }

void Notification::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_i32(out, recipient_id_);
    BinaryIO::write_i32(out, actor_id_);
    created_.write(out);
    BinaryIO::write_bool(out, read_);
}

void Notification::read(std::istream& in) {
    id_ = BinaryIO::read_i32(in);
    recipient_id_ = BinaryIO::read_i32(in);
    actor_id_ = BinaryIO::read_i32(in);
    created_.read(in);
    read_ = BinaryIO::read_bool(in);
    if (id_ <= 0 || recipient_id_ <= 0 || actor_id_ <= 0) {
        throw std::runtime_error("Damaged notification record");
    }
}

Notification* Notification::create(std::uint8_t type_tag) {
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
