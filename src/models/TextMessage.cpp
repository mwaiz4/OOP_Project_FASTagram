#include "models/TextMessage.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

TextMessage::TextMessage() = default;

TextMessage::TextMessage(int chat_id, int sender_id, const Time& sent, const std::string& text)
    : Message(chat_id, sender_id, sent), text_(checked(text)) {}

std::string TextMessage::checked(const std::string& text) {
    const std::string clean = TextParser::trim(text);
    if (clean.empty()) {
        throw ValidationError("Message cannot be empty");
    }
    if (clean.size() > kMaxText) {
        throw ValidationError("Message can be at most 1000 characters");
    }
    return clean;
}

const std::string& TextMessage::text() const { return text_; }
MessageType TextMessage::type() const { return MessageType::Text; }
std::string TextMessage::preview() const { return text_; }

void TextMessage::write(std::ostream& out) const {
    Message::write(out);
    BinaryIO::write_string(out, text_);
}

void TextMessage::read(std::istream& in) {
    Message::read(in);
    text_ = checked(BinaryIO::read_string(in));
}
