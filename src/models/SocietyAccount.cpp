#include "models/SocietyAccount.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

SocietyAccount::SocietyAccount() = default;

SocietyAccount::SocietyAccount(const std::string& username, const std::string& display_name,
                               const std::string& password, const std::string& description)
    : Account(username, display_name, password) {
    set_description(description);
}

const std::string& SocietyAccount::description() const { return description_; }

void SocietyAccount::set_description(const std::string& description) {
    const std::string clean = TextParser::trim(description);
    if (clean.size() > kMaxDescription) {
        throw ValidationError("Description can be at most 150 characters");
    }
    description_ = clean;
}

AccountType SocietyAccount::type() const { return AccountType::Society; }
std::string SocietyAccount::badge() const { return "Society"; }
std::string SocietyAccount::subtitle() const { return "Society account"; }
bool SocietyAccount::can_post_notice() const { return true; }
bool SocietyAccount::has_society_page() const { return true; }
std::string SocietyAccount::page_description() const { return description_; }

void SocietyAccount::write(std::ostream& out) const {
    Account::write(out);
    BinaryIO::write_string(out, description_);
}

void SocietyAccount::read(std::istream& in) {
    Account::read(in);
    set_description(BinaryIO::read_string(in));
}
