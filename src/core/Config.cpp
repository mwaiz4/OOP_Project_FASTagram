#include "core/Config.h"

#include "core/FileError.h"
#include "core/TextParser.h"

#include <istream>
#include <ostream>
#include <string>

namespace {

int parse_int(const std::string& key, const std::string& value) {
    try {
        std::size_t used = 0;
        const int number = std::stoi(value, &used);
        if (used != value.size()) {
            throw FileError("config.txt: '" + key + "' is not a whole number");
        }
        return number;
    } catch (const std::logic_error&) {
        throw FileError("config.txt: '" + key + "' is not a whole number");
    }
}

} // namespace

int Config::next_id(const std::string& kind) const {
    const auto found = next_ids.find(kind);
    return found == next_ids.end() ? 1 : found->second;
}

std::ostream& operator<<(std::ostream& out, const Config& config) {
    out << "# FASTagram settings. Lines are key=value; lines starting with # are ignored.\n";
    out << "theme=" << (config.dark_theme ? "dark" : "light") << '\n';
    out << "window_width=" << config.window_width << '\n';
    out << "window_height=" << config.window_height << '\n';
    out << "usage_limit_minutes=" << config.usage_limit_minutes << '\n';
    out << "desktop_notifications=" << (config.desktop_notifications ? "on" : "off") << '\n';
    for (const auto& entry : config.next_ids) {
        out << "next_id." << entry.first << '=' << entry.second << '\n';
    }
    return out;
}

std::istream& operator>>(std::istream& in, Config& config) {
    std::string line;
    int line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        line = TextParser::trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            throw FileError("config.txt line " + std::to_string(line_number) + " has no '='");
        }
        const std::string key = TextParser::trim(line.substr(0, equals));
        const std::string value = TextParser::trim(line.substr(equals + 1));

        if (key == "theme") {
            if (value != "dark" && value != "light") {
                throw FileError("config.txt: theme must be light or dark");
            }
            config.dark_theme = value == "dark";
        } else if (key == "window_width") {
            config.window_width = parse_int(key, value);
        } else if (key == "window_height") {
            config.window_height = parse_int(key, value);
        } else if (key == "usage_limit_minutes") {
            config.usage_limit_minutes = parse_int(key, value);
        } else if (key == "desktop_notifications") {
            if (value != "on" && value != "off") {
                throw FileError("config.txt: desktop_notifications must be on or off");
            }
            config.desktop_notifications = value == "on";
        } else if (key.rfind("next_id.", 0) == 0) {
            const int id = parse_int(key, value);
            if (id < 1) {
                throw FileError("config.txt: " + key + " must be at least 1");
            }
            config.next_ids[key.substr(8)] = id;
        }
        // Unknown keys are ignored so older files keep working.
    }
    return in;
}
