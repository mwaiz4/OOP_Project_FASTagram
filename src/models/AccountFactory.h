#pragma once

#include <cstdint>

class Account;

// Turns the type tag of a users.dat record into the right derived class
// (D1). The empty object then reads the rest of the record itself.
class AccountFactory {
public:
    AccountFactory() = delete;

    // Caller owns the returned account. Throws std::runtime_error on an
    // unknown tag (a damaged file).
    static Account* create(std::uint8_t type_tag);
};
