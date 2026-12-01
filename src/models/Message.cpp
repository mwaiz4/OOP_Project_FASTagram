#include "models/Message.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"
#include "models/PhotoMessage.h"
#include "models/TextMessage.h"

#include <stdexcept>
#include <string>

int Message::next_id_ = 1;

Message::Message()
    : id_(0), chat_id_(0), sender_id_(0), sent_(0) {}

Message::Message(int chat_id, int sender_id, const Time& sent)
    : id_(0), chat_id_(chat_id), sender_id_(sender_id), sent_(sent) {
    if (chat_id <= 0 || sender_id <= 0) {
        throw ValidationError("A message needs a chat and a sender");
    }
    id_ = next_id_++;
}

Message::~Message() = default;

void Message::set_next_id(int next_id) { next_id_ = next_id < 1 ? 1 : next_id; }
int Message::peek_next_id() { return next_id_; }

int Message::id() const { return id_; }
int Message::chat_id() const { return chat_id_; }
int Message::sender_id() const { return sender_id_; }
const Time& Message::sent() const { return sent_; }
const MessageStatus& Message::status() const { return status_; }
bool Message::mark_delivered() { return status_.advance_to(MessageStatus::State::Delivered); }
bool Message::mark_seen() { return status_.advance_to(MessageStatus::State::Seen); }
std::string Message::image_name() const { return ""; }

void Message::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_i32(out, chat_id_);
    BinaryIO::write_i32(out, sender_id_);
    sent_.write(out);
    status_.write(out);
}

void Message::read(std::istream& in) {
    id_ = BinaryIO::read_i32(in);
    chat_id_ = BinaryIO::read_i32(in);
    sender_id_ = BinaryIO::read_i32(in);
    sent_.read(in);
    status_.read(in);
    if (id_ <= 0 || chat_id_ <= 0 || sender_id_ <= 0) {
        throw std::runtime_error("Damaged message record");
    }
}

Message* Message::create(std::uint8_t type_tag) {
    switch (static_cast<MessageType>(type_tag)) {
    case MessageType::Text: return new TextMessage();
    case MessageType::Photo: return new PhotoMessage();
    }
    throw std::runtime_error("Unknown message type tag " + std::to_string(type_tag));
}
