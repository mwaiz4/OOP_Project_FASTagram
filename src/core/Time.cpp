#include "core/Time.h"

#include "core/BinaryIO.h"

#include <ctime>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

namespace {

bool get_local_time(Time::seconds_type seconds, std::tm& result) {
    const std::time_t value = static_cast<std::time_t>(seconds);
#ifdef _WIN32
    return localtime_s(&result, &value) == 0;
#else
    return localtime_r(&value, &result) != nullptr;
#endif
}

std::tm local_parts(Time::seconds_type seconds) {
    std::tm parts{};
    if (!get_local_time(seconds, parts)) {
        throw std::runtime_error("Could not convert time to a local date");
    }
    return parts;
}

std::string format(Time::seconds_type seconds, const char* pattern) {
    const std::tm parts = local_parts(seconds);
    char buffer[64]{};
    if (std::strftime(buffer, sizeof(buffer), pattern, &parts) == 0) {
        throw std::runtime_error("Could not format time");
    }
    return buffer;
}

// Days since 1970-01-01 for a calendar date (Howard Hinnant's algorithm).
long long days_from_civil(long long year, unsigned month, unsigned day) {
    year -= month <= 2 ? 1 : 0;
    const long long era = (year >= 0 ? year : year - 399) / 400;
    const unsigned year_of_era = static_cast<unsigned>(year - era * 400);
    const unsigned day_of_year = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
    const unsigned day_of_era = year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
    return era * 146097 + static_cast<long long>(day_of_era) - 719468;
}

} // namespace

Time::clock_fn Time::clock_source_ = nullptr;

Time::Time(seconds_type seconds)
    : seconds_(seconds) {
    if (seconds < 0) {
        throw std::invalid_argument("Time cannot be negative");
    }
}

Time Time::now() {
    if (clock_source_ != nullptr) {
        return Time(clock_source_());
    }
    const std::time_t current = std::time(nullptr);
    if (current == static_cast<std::time_t>(-1) || current < 0) {
        throw std::runtime_error("Could not read the system clock");
    }
    return Time(static_cast<seconds_type>(current));
}

void Time::set_clock(clock_fn fn) noexcept {
    clock_source_ = fn;
}

Time::seconds_type Time::seconds() const noexcept {
    return seconds_;
}

std::string Time::label() const {
    const Time current = Time::now();
    const seconds_type diff = current - *this;

    if (diff < kMinute) {
        return "Just now";
    }
    if (diff < kHour) {
        return std::to_string(diff / kMinute) + " min ago";
    }
    if (diff < kDay && day_number() == current.day_number()) {
        return std::to_string(diff / kHour) + " h ago";
    }
    if (current.day_number() - day_number() == 1) {
        return "Yesterday";
    }
    if (diff < kDay) {
        return std::to_string(diff / kHour) + " h ago";
    }

    std::string text = format(seconds_, "%d %b");
    if (text.size() >= 2 && text[0] == '0') {
        text.erase(0, 1);
    }
    return text;
}

std::string Time::clock_text() const {
    return format(seconds_, "%H:%M");
}

std::string Time::date_text() const {
    return format(seconds_, "%Y-%m-%d %H:%M:%S");
}

long long Time::day_number() const {
    const std::tm parts = local_parts(seconds_);
    return days_from_civil(parts.tm_year + 1900LL,
                           static_cast<unsigned>(parts.tm_mon + 1),
                           static_cast<unsigned>(parts.tm_mday));
}

void Time::write(std::ostream& out) const {
    BinaryIO::write_i64(out, static_cast<std::int64_t>(seconds_));
}

void Time::read(std::istream& in) {
    const std::int64_t value = BinaryIO::read_i64(in);
    if (value < 0) {
        throw std::runtime_error("File contains a negative time value");
    }
    seconds_ = static_cast<seconds_type>(value);
}

Time::seconds_type operator-(const Time& lhs, const Time& rhs) noexcept {
    return lhs.seconds_ - rhs.seconds_;
}

Time operator+(const Time& lhs, Time::seconds_type seconds) {
    return Time(lhs.seconds_ + seconds);
}

bool operator<(const Time& lhs, const Time& rhs) noexcept { return lhs.seconds_ < rhs.seconds_; }
bool operator>(const Time& lhs, const Time& rhs) noexcept { return rhs < lhs; }
bool operator<=(const Time& lhs, const Time& rhs) noexcept { return !(rhs < lhs); }
bool operator>=(const Time& lhs, const Time& rhs) noexcept { return !(lhs < rhs); }
bool operator==(const Time& lhs, const Time& rhs) noexcept { return lhs.seconds_ == rhs.seconds_; }
bool operator!=(const Time& lhs, const Time& rhs) noexcept { return !(lhs == rhs); }

std::ostream& operator<<(std::ostream& out, const Time& time) {
    out << time.date_text();
    return out;
}
