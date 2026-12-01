#include "models/CommentNotification.h"

#include "core/BinaryIO.h"

CommentNotification::CommentNotification()
    : reply_(false) {}

CommentNotification::CommentNotification(int recipient_id, int actor_id, const Time& created,
                                         int post_id, const std::string& snippet, bool is_reply)
    : PostNotification(recipient_id, actor_id, created, post_id),
      snippet_(snippet.size() > 60 ? snippet.substr(0, 57) + "..." : snippet),
      reply_(is_reply) {}

const std::string& CommentNotification::snippet() const { return snippet_; }
bool CommentNotification::is_reply() const { return reply_; }
NotificationKind CommentNotification::kind() const { return NotificationKind::Comment; }

std::string CommentNotification::describe(const std::string& actor_name) const {
    const char* verb = reply_ ? " replied: " : " commented: ";
    return actor_name + verb + snippet_;
}

void CommentNotification::write(std::ostream& out) const {
    PostNotification::write(out);
    BinaryIO::write_string(out, snippet_);
    BinaryIO::write_bool(out, reply_);
}

void CommentNotification::read(std::istream& in) {
    PostNotification::read(in);
    snippet_ = BinaryIO::read_string(in);
    reply_ = BinaryIO::read_bool(in);
}
