#pragma once

#include <cstddef>
#include <string>

// Seals the bytes of a binary data file (B7, encrypted data files) and opens
// them again. Encrypt-then-MAC:
//
//   "FTE1" | nonce (12 bytes) | ChaCha20 ciphertext | HMAC-SHA256 tag (32 bytes)
//
// The tag covers everything before it, so a file that was damaged or edited
// outside the program is refused instead of being loaded. The 32-byte master
// key is split into an encryption key and a separate MAC key with HMAC.
class DataCipher {
public:
    static constexpr char kMagic[4] = {'F', 'T', 'E', '1'};
    static constexpr std::size_t kKeySize = 32;

    // Throws std::invalid_argument when the key is not 32 bytes.
    explicit DataCipher(const std::string& master_key);

    std::string seal(const std::string& plain) const;
    // Throws std::runtime_error when the bytes are not a sealed file or were
    // changed.
    std::string open(const std::string& sealed) const;

    // True when the bytes start like a sealed file.
    static bool is_sealed(const std::string& bytes);

private:
    std::string encryption_key_;
    std::string mac_key_;
};
