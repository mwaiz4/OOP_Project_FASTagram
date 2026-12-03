#include "models/StudentAccount.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"

StudentAccount::StudentAccount() = default;

StudentAccount::StudentAccount(const std::string& username, const std::string& display_name,
                               const std::string& password, const RollNumber& roll_number)
    : Account(username, display_name, password), roll_number_(roll_number) {
    if (roll_number_.empty()) {
        throw ValidationError("Students need a roll number");
    }
}

const RollNumber& StudentAccount::roll_number() const { return roll_number_; }
bool StudentAccount::has_roll_number(const RollNumber& roll) const { return roll_number_ == roll; }
std::string StudentAccount::roll_number_text() const { return roll_number_.str(); }
AccountType StudentAccount::type() const { return AccountType::Student; }
std::string StudentAccount::badge() const { return "Student"; }
std::string StudentAccount::subtitle() const { return roll_number_.str(); }

void StudentAccount::write(std::ostream& out) const {
    Account::write(out);
    BinaryIO::write_string(out, roll_number_.str());
}

void StudentAccount::read(std::istream& in) {
    Account::read(in);
    roll_number_ = RollNumber(BinaryIO::read_string(in));
}
