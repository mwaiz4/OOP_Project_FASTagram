#pragma once

#include "models/Account.h"

// The built-in practice partner (M6). It is an account like any other, with
// its own way of behaving: it answers chat messages after a short delay, so
// everything that needs a second user can be demonstrated on one computer.
class BotAccount : public Account {
public:
    BotAccount();
    BotAccount(const std::string& username, const std::string& display_name,
               const std::string& password);

    // The reply the bot sends to a message. Same input, same answer.
    std::string reply_to(const std::string& message) const;

    AccountType type() const override;
    std::string badge() const override;
    std::string subtitle() const override;
    bool is_bot() const override;
};
