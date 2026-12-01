#pragma once

#include <cstdint>

class Message;

// Turns the type tag of a saved message into the right derived class (D1).
class MessageFactory {
public:
    MessageFactory() = delete;
    static Message* create(std::uint8_t type_tag);  // caller owns the result
};
