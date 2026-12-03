#include "core/PasswordHash.h"

#include "core/Sha256.h"
#include "platform/SecureRandom.h"

#include <cstdint>
#include <stdexcept>

namespace {

const char kPrefix[] = "pbkdf2-sha256";

bool is_hex(const std::string& text) {
    for (char c : text) {
        const bool digit = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!digit) {
            return false;
        }
    }
    return !text.empty();
}

} // namespace

PasswordHash::PasswordHash() = default;
PasswordHash::PasswordHash(const std::string& stored) : stored_(stored) {}

std::string PasswordHash::pbkdf2(const std::string& password, const std::string& salt, int rounds) {
    // U1 = HMAC(P, S || INT(1)); Ui = HMAC(P, Ui-1); result = U1 ^ U2 ^ ... ^ Urounds
    Sha256 inner;
    Sha256 outer;
    Sha256::hmac_start(reinterpret_cast<const std::uint8_t*>(password.data()), password.size(), inner, outer);
    std::string first = salt;
    first += std::string("\0\0\0\1", 4);
    Sha256::Digest u =
        Sha256::hmac_finish(inner, outer, reinterpret_cast<const std::uint8_t*>(first.data()), first.size());
    Sha256::Digest result = u;
    for (int i = 1; i < rounds; ++i) {
        u = Sha256::hmac_finish(inner, outer, u.data(), u.size());
        for (std::size_t j = 0; j < result.size(); ++j) {
            result[j] = static_cast<std::uint8_t>(result[j] ^ u[j]);
        }
    }
    return std::string(reinterpret_cast<const char*>(result.data()), result.size());
}

PasswordHash PasswordHash::create(const std::string& password) {
    const std::string salt = SecureRandom::bytes(kSaltBytes);  // the system's cryptographic generator
    const std::string key = pbkdf2(password, salt, kRounds);
    const auto* salt_bytes = reinterpret_cast<const std::uint8_t*>(salt.data());
    const auto* key_bytes = reinterpret_cast<const std::uint8_t*>(key.data());
    return PasswordHash(std::string(kPrefix) + "$" + std::to_string(kRounds) + "$" +
                        Sha256::to_hex(salt_bytes, salt.size()) + "$" + Sha256::to_hex(key_bytes, key.size()));
}

PasswordHash PasswordHash::parse(const std::string& stored) {
    if (stored.size() == 16 && is_hex(stored)) {
        return PasswordHash(stored);  // legacy FNV-1a
    }
    // prefix $ rounds $ salt $ hash
    const std::size_t a = stored.find('$');
    const std::size_t b = a == std::string::npos ? a : stored.find('$', a + 1);
    const std::size_t c = b == std::string::npos ? b : stored.find('$', b + 1);
    if (c == std::string::npos || stored.substr(0, a) != kPrefix) {
        throw std::invalid_argument("unknown password hash");
    }
    const std::string rounds = stored.substr(a + 1, b - a - 1);
    const std::string salt = stored.substr(b + 1, c - b - 1);
    const std::string hash = stored.substr(c + 1);
    if (rounds.empty() || rounds.size() > 7 || rounds.find_first_not_of("0123456789") != std::string::npos ||
        std::stoi(rounds) < 1000 || !is_hex(salt) || salt.size() < 16 || !is_hex(hash) || hash.size() != 64) {
        throw std::invalid_argument("damaged password hash");
    }
    return PasswordHash(stored);
}

PasswordHash PasswordHash::legacy(const std::string& username, const std::string& password) {
    return PasswordHash(legacy_text(username, password));
}

bool PasswordHash::is_legacy() const { return stored_.size() == 16 && stored_.find('$') == std::string::npos; }
const std::string& PasswordHash::str() const { return stored_; }

bool PasswordHash::matches(const std::string& password, const std::string& username) const {
    if (stored_.empty()) {
        return false;
    }
    if (is_legacy()) {
        return Sha256::equal(legacy_text(username, password), stored_);
    }
    const std::size_t a = stored_.find('$');
    const std::size_t b = stored_.find('$', a + 1);
    const std::size_t c = stored_.find('$', b + 1);
    const int rounds = std::stoi(stored_.substr(a + 1, b - a - 1));
    const std::string salt = Sha256::from_hex(stored_.substr(b + 1, c - b - 1));
    const std::string expected = Sha256::from_hex(stored_.substr(c + 1));
    return Sha256::equal(pbkdf2(password, salt, rounds), expected);
}

// The FNV-1a 64-bit hash older versions stored. Kept only to check (and then
// replace) the passwords of accounts saved before B6.
std::string PasswordHash::legacy_text(const std::string& username, const std::string& password) {
    std::uint64_t hash = 1469598103934665603ULL;
    const std::string input = "fastagram:" + username + ":" + password;
    for (unsigned char c : input) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    static const char digits[] = "0123456789abcdef";
    std::string text(16, '0');
    for (int i = 15; i >= 0; --i) {
        text[static_cast<std::size_t>(i)] = digits[hash & 0xF];
        hash >>= 4;
    }
    return text;
}
