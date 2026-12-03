#pragma once

#include <cstddef>
#include <string>

// A stored password (B6, strong password hashing). A value class: it is built
// from a password with a fresh random salt and many rounds of
// PBKDF2-HMAC-SHA256 (RFC 8018), so the same password never gives the same
// text twice and guessing passwords from a stolen users.dat is slow. The
// password itself is never kept.
//
// Stored text:  pbkdf2-sha256$<rounds>$<salt hex>$<hash hex>
//
// Accounts saved by older versions hold a 16-digit FNV-1a hash instead; such
// a hash is still checked (is_legacy() is true) so nobody is locked out, and
// UserManager replaces it with a strong one at the next correct log-in.
class PasswordHash {
public:
    static constexpr int kRounds = 20000;
    static constexpr std::size_t kSaltBytes = 16;

    PasswordHash();  // matches nothing
    // A new hash of the password with a random salt.
    static PasswordHash create(const std::string& password);
    // Reads stored text; throws std::invalid_argument when it is damaged.
    static PasswordHash parse(const std::string& stored);
    // The legacy FNV-1a hash of older files, keyed by the username.
    static PasswordHash legacy(const std::string& username, const std::string& password);

    // True when the password is the one this hash was made from.
    // `username` is needed only for legacy hashes.
    bool matches(const std::string& password, const std::string& username) const;
    bool is_legacy() const;
    const std::string& str() const;  // the stored text

    // PBKDF2-HMAC-SHA256 with one 32-byte block (exposed for tests).
    static std::string pbkdf2(const std::string& password, const std::string& salt, int rounds);

private:
    explicit PasswordHash(const std::string& stored);

    static std::string legacy_text(const std::string& username, const std::string& password);

    std::string stored_;
};
