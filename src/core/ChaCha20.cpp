#include "core/ChaCha20.h"

#include <stdexcept>

namespace {

inline std::uint32_t rotl(std::uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }

inline void quarter_round(std::uint32_t& a, std::uint32_t& b, std::uint32_t& c, std::uint32_t& d) {
    a += b; d ^= a; d = rotl(d, 16);
    c += d; b ^= c; b = rotl(b, 12);
    a += b; d ^= a; d = rotl(d, 8);
    c += d; b ^= c; b = rotl(b, 7);
}

std::uint32_t little_endian(const std::string& bytes, std::size_t at) {
    return static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at])) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + 1])) << 8) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + 2])) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + 3])) << 24);
}

} // namespace

ChaCha20::ChaCha20(const std::string& key, const std::string& nonce, std::uint32_t counter) : used_(64) {
    if (key.size() != kKeySize || nonce.size() != kNonceSize) {
        throw std::invalid_argument("ChaCha20 needs a 32-byte key and a 12-byte nonce");
    }
    state_[0] = 0x61707865;  // "expand 32-byte k"
    state_[1] = 0x3320646e;
    state_[2] = 0x79622d32;
    state_[3] = 0x6b206574;
    for (std::size_t i = 0; i < 8; ++i) {
        state_[4 + i] = little_endian(key, i * 4);
    }
    state_[12] = counter;
    for (std::size_t i = 0; i < 3; ++i) {
        state_[13 + i] = little_endian(nonce, i * 4);
    }
}

void ChaCha20::next_block() {
    std::uint32_t x[16];
    for (int i = 0; i < 16; ++i) {
        x[i] = state_[i];
    }
    for (int round = 0; round < 10; ++round) {  // 20 rounds: column then diagonal
        quarter_round(x[0], x[4], x[8], x[12]);
        quarter_round(x[1], x[5], x[9], x[13]);
        quarter_round(x[2], x[6], x[10], x[14]);
        quarter_round(x[3], x[7], x[11], x[15]);
        quarter_round(x[0], x[5], x[10], x[15]);
        quarter_round(x[1], x[6], x[11], x[12]);
        quarter_round(x[2], x[7], x[8], x[13]);
        quarter_round(x[3], x[4], x[9], x[14]);
    }
    for (int i = 0; i < 16; ++i) {
        const std::uint32_t word = x[i] + state_[i];
        block_[i * 4] = static_cast<std::uint8_t>(word);
        block_[i * 4 + 1] = static_cast<std::uint8_t>(word >> 8);
        block_[i * 4 + 2] = static_cast<std::uint8_t>(word >> 16);
        block_[i * 4 + 3] = static_cast<std::uint8_t>(word >> 24);
    }
    ++state_[12];  // the block counter
    used_ = 0;
}

void ChaCha20::apply(std::string& data) {
    for (char& c : data) {
        if (used_ == 64) {
            next_block();
        }
        c = static_cast<char>(static_cast<unsigned char>(c) ^ block_[used_++]);
    }
}
