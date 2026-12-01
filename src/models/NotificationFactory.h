#pragma once

#include <cstdint>

class Notification;

// Turns the type tag of a saved notification into the right class (D1).
class NotificationFactory {
public:
    NotificationFactory() = delete;
    static Notification* create(std::uint8_t type_tag);  // caller owns the result
};
