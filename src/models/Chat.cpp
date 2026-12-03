#include "models/Chat.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"
#include "models/Message.h"

#include <algorithm>
#include <stdexcept>

int Chat::next_id_ = 1;

Chat::Chat()
    : id_(0), user_a_(0), user_b_(0), created_(0) {}

Chat::Chat(int user_a, int user_b, const Time& created)
    : id_(0), user_a_(user_a), user_b_(user_b), created_(created) {
    if (user_a <= 0 || user_b <= 0 || user_a == user_b) {
        throw ValidationError("A chat needs two different people");
    }
    id_ = next_id_++;
}

Chat::~Chat() {
    clear();
}

void Chat::clear() {
    for (Message* message : messages_) {
        delete message;
    }
    messages_.clear();
}

void Chat::set_next_id(int next_id) { next_id_ = next_id < 1 ? 1 : next_id; }
int Chat::peek_next_id() { return next_id_; }

int Chat::id() const { return id_; }
bool Chat::involves(int user_id) const { return user_id == user_a_ || user_id == user_b_; }
int Chat::other_than(int user_id) const { return user_id == user_a_ ? user_b_ : user_a_; }

const Time& Chat::last_activity() const {
    return messages_.empty() ? created_ : messages_.back()->sent();
}

void Chat::add(Message* message) {
    if (message == nullptr) {
        throw std::invalid_argument("Message is missing");
    }
    if (message->chat_id() != id_ || !involves(message->sender_id())) {
        throw std::invalid_argument("Message does not belong to this chat");
    }
    messages_.push_back(message);
}

const Array<Message*>& Chat::messages() const { return messages_; }
const Message* Chat::last() const { return messages_.empty() ? nullptr : messages_.back(); }

int Chat::max_message_id() const {
    int largest = 0;
    for (const Message* message : messages_) {
        largest = std::max(largest, message->id());
    }
    return largest;
}

std::string Chat::summary_for(int viewer_id) const {
    const Message* latest = last();
    if (latest == nullptr) {
        return "Say hello";
    }
    const std::string prefix = latest->sender_id() == viewer_id ? "You: " : "";
    return prefix + TextParser::plain(latest->preview());  // marks of rich text removed (B8)
}

int Chat::unread_for(int viewer_id) const {
    int count = 0;
    for (const Message* message : messages_) {
        if (message->sender_id() != viewer_id && !message->status().is_seen()) {
            ++count;
        }
    }
    return count;
}

int Chat::mark_seen_by(int viewer_id) {
    int changed = 0;
    for (Message* message : messages_) {
        if (message->sender_id() != viewer_id && message->mark_seen()) {
            ++changed;
        }
    }
    return changed;
}

int Chat::user_a() const { return user_a_; }
int Chat::user_b() const { return user_b_; }

bool Chat::mark_delivered(int message_id) {
    for (Message* message : messages_) {
        if (message->id() == message_id) {
            return message->mark_delivered();
        }
    }
    return false;
}

int Chat::mark_delivered_older_than(const Time& cutoff, int skip_sender) {
    int changed = 0;
    for (Message* message : messages_) {
        if (message->sender_id() != skip_sender && message->sent() <= cutoff && message->mark_delivered()) {
            ++changed;
        }
    }
    return changed;
}

void Chat::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_i32(out, user_a_);
    BinaryIO::write_i32(out, user_b_);
    created_.write(out);
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(messages_.size()));
    for (const Message* message : messages_) {
        BinaryIO::write_record(out, static_cast<std::uint8_t>(message->type()), *message);
    }
}

void Chat::read(std::istream& in) {
    clear();
    id_ = BinaryIO::read_i32(in);
    user_a_ = BinaryIO::read_i32(in);
    user_b_ = BinaryIO::read_i32(in);
    created_.read(in);
    if (id_ <= 0 || user_a_ <= 0 || user_b_ <= 0 || user_a_ == user_b_) {
        throw std::runtime_error("Damaged chat record");
    }
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count > 1000000) {
        throw std::runtime_error("Damaged chat record");
    }
    for (std::uint32_t i = 0; i < count; ++i) {
        std::string bytes;
        Message* message = Message::create(BinaryIO::read_record(in, bytes));
        try {
            BinaryIO::read_into(bytes, *message);
            add(message);
        } catch (...) {
            delete message;
            throw;
        }
    }
}
