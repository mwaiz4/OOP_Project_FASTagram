#pragma once

#include "models/Account.h"

// A society posts as itself, publishes notices and has a members page (X5).
// The members are held by Id in the society's Group (groups.dat), not copied.
class SocietyAccount : public Account {
public:
    static constexpr std::size_t kMaxDescription = 150;

    SocietyAccount();
    SocietyAccount(const std::string& username, const std::string& display_name,
                   const std::string& password, const std::string& description);

    const std::string& description() const;
    void set_description(const std::string& description);

    AccountType type() const override;
    std::string badge() const override;
    std::string subtitle() const override;
    bool can_post_notice() const override;
    bool has_society_page() const override;
    std::string page_description() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string description_;
};
