#pragma once

#include <iosfwd>
#include <string>

// A FAST roll number such as "i26-1234" (X1): campus letter, two-digit batch
// year, a dash and a four-digit serial. The value validates itself, the same
// idea as Time: an invalid RollNumber can never exist.
class RollNumber {
public:
    RollNumber();                                  // empty (faculty, societies)
    explicit RollNumber(const std::string& text);  // throws ValidationError

    static bool is_valid(const std::string& text);

    bool empty() const;
    const std::string& str() const;
    char campus() const;
    int batch_year() const;
    int serial() const;

    friend bool operator==(const RollNumber& lhs, const RollNumber& rhs);
    friend bool operator!=(const RollNumber& lhs, const RollNumber& rhs);
    friend bool operator<(const RollNumber& lhs, const RollNumber& rhs);
    friend std::ostream& operator<<(std::ostream& out, const RollNumber& roll);

private:
    std::string text_;
};
