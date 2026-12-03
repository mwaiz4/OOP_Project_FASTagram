#pragma once

#include <string>

// Keeps the data key safe at rest (B7). On Windows the key is sealed with the
// Data Protection API (DPAPI), which ties it to the signed-in Windows user:
// copying data.key to another account or computer does not reveal it. On
// other systems the key is stored as it is.
class KeyProtector {
public:
    KeyProtector() = delete;

    static std::string protect(const std::string& secret);
    // Throws std::runtime_error when the blob cannot be opened here.
    static std::string unprotect(const std::string& blob);
};
