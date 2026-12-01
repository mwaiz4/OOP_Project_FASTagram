#include "core/RollNumber.h"

#include "core/ValidationError.h"

#include <cctype>
#include <ostream>

namespace {

// FAST campuses: Islamabad, Lahore, Karachi, Peshawar, Faisalabad (Chiniot).
bool is_campus_letter(char c) {
    return c == 'i' || c == 'l' || c == 'k' || c == 'p' || c == 'f';
}

bool is_digit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

std::string normalise(const std::string& text) {
    std::size_t first = 0;
    std::size_t last = text.size();
    while (first < last && std::isspace(static_cast<unsigned char>(text[first]))) {
        ++first;
    }
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) {
        --last;
    }
    std::string result = text.substr(first, last - first);
    for (char& c : result) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return result;
}

} // namespace

RollNumber::RollNumber() = default;

RollNumber::RollNumber(const std::string& text) {
    const std::string clean = normalise(text);
    if (!is_valid(clean)) {
        throw ValidationError("Roll number must look like i26-1234");
    }
    text_ = clean;
}

bool RollNumber::is_valid(const std::string& raw) {
    const std::string text = normalise(raw);
    if (text.size() != 8) {
        return false;
    }
    if (!is_campus_letter(text[0]) || !is_digit(text[1]) || !is_digit(text[2]) || text[3] != '-') {
        return false;
    }
    for (std::size_t i = 4; i < 8; ++i) {
        if (!is_digit(text[i])) {
            return false;
        }
    }
    return text.substr(4) != "0000";
}

bool RollNumber::empty() const { return text_.empty(); }
const std::string& RollNumber::str() const { return text_; }
char RollNumber::campus() const { return empty() ? '\0' : text_[0]; }
int RollNumber::batch_year() const { return empty() ? 0 : std::stoi(text_.substr(1, 2)); }
int RollNumber::serial() const { return empty() ? 0 : std::stoi(text_.substr(4)); }

bool operator==(const RollNumber& lhs, const RollNumber& rhs) { return lhs.text_ == rhs.text_; }
bool operator!=(const RollNumber& lhs, const RollNumber& rhs) { return !(lhs == rhs); }
bool operator<(const RollNumber& lhs, const RollNumber& rhs) { return lhs.text_ < rhs.text_; }

std::ostream& operator<<(std::ostream& out, const RollNumber& roll) {
    out << (roll.empty() ? "-" : roll.text_);
    return out;
}
