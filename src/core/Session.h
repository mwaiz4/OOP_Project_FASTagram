#pragma once

#include <cstddef>
#include <vector>

// Answers "who is signed in?" for the whole program (A2) without a global
// variable: Application owns one Session and hands out references to it.
// It also owns the small list of accounts that are signed in at the same
// time, so switching between them is one call (A7).
class Session {
public:
    static constexpr std::size_t kMaxOpenAccounts = 3;

    bool is_logged_in() const;
    int current_id() const;
    const std::vector<int>& open_accounts() const;
    bool is_open(int account_id) const;

    // Signs in and makes the account current. The oldest open account is
    // dropped when the list is full.
    void log_in(int account_id);

    // Signs out the current account; another open account becomes current.
    void log_out();

    // Moves to an account that is already signed in. Returns false otherwise.
    bool switch_to(int account_id);

    // Removes a deleted account from the session.
    void forget(int account_id);

private:
    int current_id_ = 0;
    std::vector<int> open_;
};
