#pragma once

#include "models/Account.h"

// An Admin may post notices and delete any post or comment (P5).
class AdminAccount : public Account {
public:
    AdminAccount();
    AdminAccount(const std::string& username, const std::string& display_name,
                 const std::string& password);

    AccountType type() const override;
    std::string badge() const override;
    bool can_post_notice() const override;
    bool can_delete_post(int author_id) const override;
    bool can_delete_comment(int comment_author_id, int post_author_id) const override;
    bool can_review_reports() const override;
};
