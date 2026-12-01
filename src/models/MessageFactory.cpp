#include "models/MessageFactory.h"

#include "models/PhotoMessage.h"
#include "models/TextMessage.h"

#include <stdexcept>
#include <string>

Message* MessageFactory::create(std::uint8_t type_tag) {
    switch (static_cast<MessageType>(type_tag)) {
    case MessageType::Text: return new TextMessage();
    case MessageType::Photo: return new PhotoMessage();
    }
    throw std::runtime_error("Unknown message type tag " + std::to_string(type_tag));
}
