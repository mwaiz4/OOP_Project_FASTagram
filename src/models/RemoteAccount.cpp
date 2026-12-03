#include "models/RemoteAccount.h"

#include "core/BinaryIO.h"
#include "core/Sha256.h"
#include "platform/SecureRandom.h"

#include <stdexcept>

namespace {

// Nobody signs in as a remote person here, so the password is random and
// never shown.
std::string random_password() {
    const std::string bytes = SecureRandom::bytes(16);
    return Sha256::to_hex(reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size());
}

} // namespace

RemoteAccount::RemoteAccount() = default;

RemoteAccount::RemoteAccount(const std::string& username, const std::string& display_name,
                             const std::string& remote_username, const std::string& host)
    : Account(username, display_name, random_password()), remote_username_(remote_username), host_(host) {}

const std::string& RemoteAccount::remote_username() const { return remote_username_; }
const std::string& RemoteAccount::host() const { return host_; }
void RemoteAccount::set_host(const std::string& host) { host_ = host; }

AccountType RemoteAccount::type() const { return AccountType::Remote; }
std::string RemoteAccount::badge() const { return "Remote"; }
std::string RemoteAccount::subtitle() const { return "@" + remote_username_ + " on " + host_; }
bool RemoteAccount::is_remote() const { return true; }
bool RemoteAccount::can_sign_in() const { return false; }

void RemoteAccount::write(std::ostream& out) const {
    Account::write(out);
    BinaryIO::write_string(out, remote_username_);
    BinaryIO::write_string(out, host_);
}

void RemoteAccount::read(std::istream& in) {
    Account::read(in);
    remote_username_ = BinaryIO::read_string(in);
    host_ = BinaryIO::read_string(in);
    if (remote_username_.empty()) {
        throw std::runtime_error("Remote account without a username");
    }
}
