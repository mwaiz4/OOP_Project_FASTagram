#include "models/AdminAccount.h"

AdminAccount::AdminAccount() = default;

AdminAccount::AdminAccount(const std::string& username, const std::string& display_name,
                           const std::string& password)
    : Account(username, display_name, password) {}

AccountType AdminAccount::type() const { return AccountType::Admin; }
std::string AdminAccount::badge() const { return "Admin"; }
bool AdminAccount::can_post_notice() const { return true; }
bool AdminAccount::can_delete_post(int) const { return true; }
bool AdminAccount::can_delete_comment(int, int) const { return true; }

bool AdminAccount::can_review_reports() const { return true; }
