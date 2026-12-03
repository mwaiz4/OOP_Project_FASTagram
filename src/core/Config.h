#pragma once

#include <iosfwd>
#include <map>
#include <string>

// Settings kept in data/config.txt (section 5): the theme, the window size,
// the next free Id of each record kind and the usage limit. It is read before
// anything else and is written as "key=value" lines a person can edit.
class Config {
public:
    bool dark_theme = false;
    int window_width = 480;
    int window_height = 820;
    int usage_limit_minutes = 0;           // 0 = no reminder (feature T5 not chosen)
    bool desktop_notifications = true;     // operating-system notifications (B9)
    std::map<std::string, int> next_ids;   // "account" -> 12, "post" -> 40, ...

    int next_id(const std::string& kind) const;  // 1 when unknown

    // Text format, written and read through stream operators (D2).
    friend std::ostream& operator<<(std::ostream& out, const Config& config);
    // Throws FileError on a line that cannot be understood.
    friend std::istream& operator>>(std::istream& in, Config& config);
};
