#pragma once

#include "core/RollNumber.h"
#include "models/Account.h"

// A student signs up with a roll number in the campus format (X1).
class StudentAccount : public Account {
public:
    StudentAccount();
    StudentAccount(const std::string& username, const std::string& display_name,
                   const std::string& password, const RollNumber& roll_number);

    const RollNumber& roll_number() const;
    bool has_roll_number(const RollNumber& roll) const override;  // RollNumber's ==
    std::string roll_number_text() const override;

    AccountType type() const override;
    std::string badge() const override;
    std::string subtitle() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    RollNumber roll_number_;
};
