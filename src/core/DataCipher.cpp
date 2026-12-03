#include "core/DataCipher.h"

#include "core/ChaCha20.h"
#include "core/Sha256.h"
#include "platform/SecureRandom.h"

#include <stdexcept>

namespace {

constexpr std::size_t kMagicSize = 4;
constexpr std::size_t kTagSize = 32;

std::string digest_text(const Sha256::Digest& digest) {
    return std::string(reinterpret_cast<const char*>(digest.data()), digest.size());
}

} // namespace

DataCipher::DataCipher(const std::string& master_key) {
    if (master_key.size() != kKeySize) {
        throw std::invalid_argument("The data key must be 32 bytes");
    }
    // Two independent keys from one: never encrypt and authenticate with the same key.
    encryption_key_ = digest_text(Sha256::hmac(master_key, "fastagram file encryption"));
    mac_key_ = digest_text(Sha256::hmac(master_key, "fastagram file authentication"));
}

bool DataCipher::is_sealed(const std::string& bytes) {
    return bytes.size() >= kMagicSize && bytes.compare(0, kMagicSize, kMagic, kMagicSize) == 0;
}

std::string DataCipher::seal(const std::string& plain) const {
    const std::string nonce = SecureRandom::bytes(ChaCha20::kNonceSize);  // fresh for every save
    std::string body = plain;
    ChaCha20(encryption_key_, nonce).apply(body);

    std::string sealed(kMagic, kMagicSize);
    sealed += nonce;
    sealed += body;
    sealed += digest_text(Sha256::hmac(mac_key_, sealed));
    return sealed;
}

std::string DataCipher::open(const std::string& sealed) const {
    if (!is_sealed(sealed) || sealed.size() < kMagicSize + ChaCha20::kNonceSize + kTagSize) {
        throw std::runtime_error("not an encrypted FASTagram file");
    }
    const std::size_t tag_at = sealed.size() - kTagSize;
    const std::string signed_part = sealed.substr(0, tag_at);
    // Check the tag before decrypting anything (encrypt-then-MAC).
    if (!Sha256::equal(digest_text(Sha256::hmac(mac_key_, signed_part)), sealed.substr(tag_at))) {
        throw std::runtime_error("the file was damaged or changed outside the program");
    }
    const std::string nonce = sealed.substr(kMagicSize, ChaCha20::kNonceSize);
    std::string body = sealed.substr(kMagicSize + ChaCha20::kNonceSize, tag_at - kMagicSize - ChaCha20::kNonceSize);
    ChaCha20(encryption_key_, nonce).apply(body);
    return body;
}
