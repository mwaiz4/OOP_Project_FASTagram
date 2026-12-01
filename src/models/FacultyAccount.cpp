#include "models/FacultyAccount.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

FacultyAccount::FacultyAccount() = default;

FacultyAccount::FacultyAccount(const std::string& username, const std::string& display_name,
                               const std::string& password, const std::string& department)
    : Account(username, display_name, password) {
    set_department(department);
}

const std::string& FacultyAccount::department() const { return department_; }

void FacultyAccount::set_department(const std::string& department) {
    const std::string clean = TextParser::trim(department);
    if (clean.empty() || clean.size() > kMaxDepartment) {
        throw ValidationError("Department must be 1 to 60 characters");
    }
    department_ = clean;
}

AccountType FacultyAccount::type() const { return AccountType::Faculty; }
std::string FacultyAccount::badge() const { return "Faculty"; }
std::string FacultyAccount::subtitle() const { return department_; }
bool FacultyAccount::can_post_notice() const { return true; }

void FacultyAccount::write(std::ostream& out) const {
    Account::write(out);
    BinaryIO::write_string(out, department_);
}

void FacultyAccount::read(std::istream& in) {
    Account::read(in);
    set_department(BinaryIO::read_string(in));
}
