#pragma once

#include "models/Account.h"

// Faculty members may publish notices (X2).
class FacultyAccount : public Account {
public:
    static constexpr std::size_t kMaxDepartment = 60;

    FacultyAccount();
    FacultyAccount(const std::string& username, const std::string& display_name,
                   const std::string& password, const std::string& department);

    const std::string& department() const;
    void set_department(const std::string& department);

    AccountType type() const override;
    std::string badge() const override;
    std::string subtitle() const override;
    bool can_post_notice() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string department_;
};
