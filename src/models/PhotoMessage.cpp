#include "models/PhotoMessage.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"

#include <stdexcept>

PhotoMessage::PhotoMessage() = default;

PhotoMessage::PhotoMessage(int chat_id, int sender_id, const Time& sent, const std::string& image)
    : Message(chat_id, sender_id, sent), image_(image) {
    if (image_.empty()) {
        throw ValidationError("A photo message needs a picture");
    }
}

const std::string& PhotoMessage::image() const { return image_; }
MessageType PhotoMessage::type() const { return MessageType::Photo; }
std::string PhotoMessage::preview() const { return "Sent a photo"; }
std::string PhotoMessage::image_name() const { return image_; }

void PhotoMessage::write(std::ostream& out) const {
    Message::write(out);
    BinaryIO::write_string(out, image_);
}

void PhotoMessage::read(std::istream& in) {
    Message::read(in);
    image_ = BinaryIO::read_string(in);
    if (image_.empty()) {
        throw std::runtime_error("Damaged photo message");
    }
}
