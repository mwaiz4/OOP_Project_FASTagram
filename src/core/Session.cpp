#include "core/Session.h"
#include "core/Array.h"

#include <algorithm>
#include <stdexcept>

bool Session::is_logged_in() const { return current_id_ != 0; }
int Session::current_id() const { return current_id_; }
const Array<int>& Session::open_accounts() const { return open_; }

bool Session::is_open(int account_id) const {
    return std::find(open_.begin(), open_.end(), account_id) != open_.end();
}

void Session::log_in(int account_id) {
    if (account_id <= 0) {
        throw std::invalid_argument("Account ID must be positive");
    }
    if (!is_open(account_id)) {
        if (open_.size() >= kMaxOpenAccounts) {
            open_.erase(open_.begin());
        }
        open_.push_back(account_id);
    }
    current_id_ = account_id;
}

void Session::log_out() {
    forget(current_id_);
}

bool Session::switch_to(int account_id) {
    if (!is_open(account_id)) {
        return false;
    }
    current_id_ = account_id;
    return true;
}

void Session::forget(int account_id) {
    open_.erase(std::remove(open_.begin(), open_.end(), account_id), open_.end());
    if (current_id_ == account_id) {
        current_id_ = open_.empty() ? 0 : open_.back();
    }
}
