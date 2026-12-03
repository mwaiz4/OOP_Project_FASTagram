#pragma once

#include <cstddef>
#include <string>

// Random bytes from the operating system's cryptographic generator
// (BCryptGenRandom on Windows). Used for password salts (B6), file nonces
// and the data key (B7), where a predictable generator would be a weakness.
class SecureRandom {
public:
    SecureRandom() = delete;

    // Throws std::runtime_error when the system generator is unavailable.
    static std::string bytes(std::size_t count);
};
