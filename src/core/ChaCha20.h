#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// The ChaCha20 stream cipher (RFC 8439), written for the project (B7). It
// turns a 32-byte key, a 12-byte nonce and a block counter into a stream of
// pseudo-random bytes that is XOR-ed with the data, so the same call
// encrypts and decrypts. A nonce must never be used twice with one key;
// DataCipher draws a fresh random one for every save.
class ChaCha20 {
public:
    static constexpr std::size_t kKeySize = 32;
    static constexpr std::size_t kNonceSize = 12;

    // Throws std::invalid_argument for a key or nonce of the wrong size.
    ChaCha20(const std::string& key, const std::string& nonce, std::uint32_t counter = 1);

    // XORs the key stream into the bytes, continuing where the last call ended.
    void apply(std::string& data);

private:
    void next_block();

    std::uint32_t state_[16];
    std::uint8_t block_[64];
    std::size_t used_;  // bytes of block_ already used
};
