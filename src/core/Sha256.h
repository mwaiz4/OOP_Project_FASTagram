#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

// SHA-256 (FIPS 180-4), written for the project so no outside library is
// needed (B6, B7). It hashes in pieces: update() any number of times, then
// finish(). HMAC-SHA256 (RFC 2104) is built on it for password hashing and
// for checking that a data file was not changed.
class Sha256 {
public:
    using Digest = std::array<std::uint8_t, 32>;
    static constexpr std::size_t kBlockSize = 64;

    Sha256();

    void update(const void* data, std::size_t size);
    void update(const std::string& text);
    // The digest of everything given so far. The object is reset afterwards.
    Digest finish();

    static Digest hash(const std::string& data);
    static Digest hmac(const std::string& key, const std::string& message);
    static Digest hmac(const std::uint8_t* key, std::size_t key_size, const std::uint8_t* message,
                       std::size_t message_size);

    // HMAC in two steps, for many messages under one key (PBKDF2): start()
    // hashes the key pads once, finish() reuses copies of those states.
    static void hmac_start(const std::uint8_t* key, std::size_t key_size, Sha256& inner, Sha256& outer);
    static Digest hmac_finish(const Sha256& inner_start, const Sha256& outer_start, const std::uint8_t* message,
                              std::size_t message_size);

    static std::string to_hex(const std::uint8_t* bytes, std::size_t size);
    static std::string to_hex(const Digest& digest);
    // Throws std::invalid_argument for odd lengths or non-hex characters.
    static std::string from_hex(const std::string& hex);

    // Compares in time that does not depend on where the inputs differ, so a
    // timing attacker learns nothing from a failed check.
    static bool equal(const std::string& a, const std::string& b);

private:
    void reset();
    void compress(const std::uint8_t* block);

    std::uint32_t state_[8];
    std::uint8_t buffer_[kBlockSize];
    std::size_t buffered_;
    std::uint64_t total_bytes_;
};
