#pragma once

#include "models/Account.h"

// A person using FASTagram on another computer (B2). Like the practice
// partner, it is an account like any other with its own way of behaving: it
// can be chatted with and appears in the chat list, but nobody can sign in
// as it here, and its messages travel over the network instead of being
// delivered on a timer. The family grows by one class; no screen changes.
class RemoteAccount : public Account {
public:
    RemoteAccount();
    // username is the local name chosen for them (unique here);
    // remote_username is their username on their own computer.
    RemoteAccount(const std::string& username, const std::string& display_name, const std::string& remote_username,
                  const std::string& host);

    const std::string& remote_username() const;
    const std::string& host() const;  // the address they last connected from
    void set_host(const std::string& host);

    AccountType type() const override;
    std::string badge() const override;
    std::string subtitle() const override;
    bool is_remote() const override;
    bool can_sign_in() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string remote_username_;
    std::string host_;
};
