#pragma once

#include <iosfwd>
#include <string>

// A point in time, stored as seconds since the Unix epoch (P7).
// Value-like: copied freely, compared and subtracted through operators.
class Time {
public:
    using seconds_type = long long;
    using clock_fn = seconds_type (*)();

    // Negative values are invalid.
    explicit Time(seconds_type seconds = 0);

    static Time now();

    // Replaces the system clock (used by tests). Pass nullptr to restore it.
    static void set_clock(clock_fn fn) noexcept;

    seconds_type seconds() const noexcept;

    std::string label() const;       // "Just now", "5 min ago", "Yesterday", "12 Mar"
    std::string clock_text() const;  // "14:05"
    std::string date_text() const;   // "2026-11-26 14:05:09" (logs and exports)
    long long day_number() const;    // local calendar day number, for streaks

    void write(std::ostream& out) const;
    void read(std::istream& in);

    friend seconds_type operator-(const Time& lhs, const Time& rhs) noexcept;
    friend Time operator+(const Time& lhs, seconds_type seconds);
    friend bool operator<(const Time& lhs, const Time& rhs) noexcept;
    friend bool operator>(const Time& lhs, const Time& rhs) noexcept;
    friend bool operator<=(const Time& lhs, const Time& rhs) noexcept;
    friend bool operator>=(const Time& lhs, const Time& rhs) noexcept;
    friend bool operator==(const Time& lhs, const Time& rhs) noexcept;
    friend bool operator!=(const Time& lhs, const Time& rhs) noexcept;
    friend std::ostream& operator<<(std::ostream& out, const Time& time);

    static constexpr seconds_type kMinute = 60;
    static constexpr seconds_type kHour = 3600;
    static constexpr seconds_type kDay = 86400;

private:
    seconds_type seconds_;
    static clock_fn clock_source_;
};
