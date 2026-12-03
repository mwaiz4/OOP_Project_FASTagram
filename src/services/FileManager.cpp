#include "services/FileManager.h"
#include "core/Array.h"

#include "core/DataCipher.h"
#include "core/FileError.h"
#include "core/TextParser.h"
#include "models/Account.h"
#include "models/Profile.h"
#include "platform/KeyProtector.h"
#include "platform/SecureRandom.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

FileManager::FileManager(const std::string& data_dir)
    : data_dir_(data_dir) {}

const std::string& FileManager::data_dir() const { return data_dir_; }

std::string FileManager::path_of(const std::string& name) const {
    return (fs::path(data_dir_) / name).string();
}

bool FileManager::exists(const std::string& name) const {
    std::error_code error;
    return fs::exists(path_of(name), error);
}

void FileManager::ensure_folder() const {
    std::error_code error;
    fs::create_directories(data_dir_, error);
    if (error) {
        throw FileError("Cannot create the data folder '" + data_dir_ + "'");
    }
}

void FileManager::replace_file(const std::string& temp_path, const std::string& final_path) const {
    std::error_code error;
    fs::rename(temp_path, final_path, error);
    if (error) {
        // Some systems refuse to rename over an existing file.
        std::error_code ignored;
        fs::remove(final_path, ignored);
        fs::rename(temp_path, final_path, error);
    }
    if (error) {
        throw FileError("Cannot save " + final_path + ": " + error.message());
    }
}

const std::string& FileManager::data_key(bool create) const {
    if (!key_.empty()) {
        return key_;
    }
    if (exists("data.key")) {
        std::ifstream in(path_of("data.key"), std::ios::binary);
        const std::string blob((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        try {
            key_ = KeyProtector::unprotect(blob);
        } catch (const std::runtime_error& error) {
            throw FileError(std::string("data.key cannot be opened: ") + error.what());
        }
        if (key_.size() != DataCipher::kKeySize) {
            key_.clear();
            throw FileError("data.key is damaged");
        }
        return key_;
    }
    if (!create) {
        throw FileError("data.key is missing, so the encrypted files cannot be read");
    }
    ensure_folder();
    const std::string key = SecureRandom::bytes(DataCipher::kKeySize);
    std::ofstream out(path_of("data.key"), std::ios::binary | std::ios::trunc);
    const std::string blob = KeyProtector::protect(key);
    out.write(blob.data(), static_cast<std::streamsize>(blob.size()));
    out.flush();
    if (!out) {
        throw FileError("Cannot write data.key");
    }
    key_ = key;
    return key_;
}

void FileManager::save_binary(const std::string& name, const Writer& writer) const {
    ensure_folder();
    const std::string final_path = path_of(name);
    const std::string temp_path = final_path + ".tmp";
    // The records are written to memory, sealed, then written to disk (B7).
    std::ostringstream plain(std::ios::binary);
    try {
        writer(plain);
    } catch (const std::exception& error) {
        throw FileError("Cannot save " + name + ": " + error.what());
    }
    const std::string sealed = DataCipher(data_key(true)).seal(plain.str());
    {
        std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw FileError("Cannot write " + name);
        }
        out.write(sealed.data(), static_cast<std::streamsize>(sealed.size()));
        out.flush();
        if (!out) {
            throw FileError("Cannot finish writing " + name);
        }
    }
    replace_file(temp_path, final_path);
}

bool FileManager::load_binary(const std::string& name, const Reader& reader) const {
    if (!exists(name)) {
        return false;
    }
    std::ifstream file(path_of(name), std::ios::binary);
    if (!file) {
        throw FileError("Cannot open " + name);
    }
    std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (DataCipher::is_sealed(bytes)) {
        try {
            bytes = DataCipher(data_key(false)).open(bytes);
        } catch (const FileError&) {
            throw;
        } catch (const std::exception& error) {
            throw FileError(name + " could not be decrypted (" + error.what() + ")");
        }
    }
    // Otherwise a plain file from an older version: read as it is, saved encrypted next time.
    std::istringstream in(bytes, std::ios::binary);
    try {
        reader(in);
    } catch (const FileError&) {
        throw;
    } catch (const std::exception& error) {
        throw FileError(name + " is damaged (" + error.what() + ")");
    }
    // Anything left after the last record means the file is not what we wrote.
    if (in.peek() != std::istringstream::traits_type::eof()) {
        throw FileError(name + " is damaged (unexpected data at the end)");
    }
    return true;
}

void FileManager::quarantine(const std::string& name) const {
    std::error_code error;
    const std::string path = path_of(name);
    fs::remove(path + ".damaged", error);
    fs::rename(path, path + ".damaged", error);
}

void FileManager::save_text(const std::string& name, const Writer& writer) const {
    ensure_folder();
    const std::string final_path = path_of(name);
    const std::string temp_path = final_path + ".tmp";
    {
        std::ofstream out(temp_path, std::ios::trunc);
        if (!out) {
            throw FileError("Cannot write " + name);
        }
        writer(out);
        out.flush();
        if (!out) {
            throw FileError("Cannot finish writing " + name);
        }
    }
    replace_file(temp_path, final_path);
}

Config FileManager::load_config() const {
    Config config;
    if (!exists("config.txt")) {
        return config;
    }
    std::ifstream in(path_of("config.txt"));
    if (!in) {
        throw FileError("Cannot open config.txt");
    }
    in >> config;
    return config;
}

void FileManager::save_config(const Config& config) const {
    save_text("config.txt", [&config](std::ostream& out) { out << config; });
}

void FileManager::save_users_index(const Array<Account*>& accounts) const {
    save_text("users_index.txt", [&accounts](std::ostream& out) {
        out << "# username roll_number id\n";
        for (const Account* account : accounts) {
            out << account->username() << ' ' << account->roll_number_text() << ' ' << account->id() << '\n';
        }
    });
}

std::map<std::string, Array<int>> FileManager::load_tags() const {
    std::map<std::string, Array<int>> tags;
    if (!exists("tags.txt")) {
        throw FileError("tags.txt is missing");
    }
    std::ifstream in(path_of("tags.txt"));
    std::string line;
    int line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        line = TextParser::trim(line);
        if (line.empty()) {
            continue;
        }
        std::istringstream words(line);
        std::string tag;
        words >> tag;
        if (tag.size() < 2 || tag[0] != '#') {
            throw FileError("tags.txt line " + std::to_string(line_number) + " has no #tag");
        }
        Array<int>& ids = tags[TextParser::lower(tag.substr(1))];
        std::string word;
        while (words >> word) {
            try {
                std::size_t used = 0;
                const int id = std::stoi(word, &used);
                if (used != word.size() || id <= 0) {
                    throw std::invalid_argument("bad id");
                }
                ids.push_back(id);
            } catch (const std::logic_error&) {
                throw FileError("tags.txt line " + std::to_string(line_number) +
                                " has a bad post Id");
            }
        }
    }
    return tags;
}

void FileManager::save_tags(const std::map<std::string, Array<int>>& tags) const {
    save_text("tags.txt", [&tags](std::ostream& out) {
        for (const auto& entry : tags) {
            if (entry.second.empty()) {
                continue;
            }
            out << '#' << entry.first;
            for (int id : entry.second) {
                out << ' ' << id;
            }
            out << '\n';
        }
    });
}

std::map<int, RecentSearches> FileManager::load_recent_searches() const {
    std::map<int, RecentSearches> recent;
    if (!exists("recent_searches.txt")) {
        return recent;
    }
    std::ifstream in(path_of("recent_searches.txt"));
    std::string line;
    int line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        if (TextParser::trim(line).empty()) {
            continue;
        }
        const std::size_t tab = line.find('\t');
        try {
            std::size_t used = 0;
            const std::string id_text = line.substr(0, tab);
            const int id = std::stoi(id_text, &used);
            if (used != id_text.size() || id <= 0) {
                throw std::invalid_argument("id");
            }
            std::istringstream rest(tab == std::string::npos ? std::string() : line.substr(tab + 1));
            rest >> recent[id];  // RecentSearches reads its own terms
        } catch (const std::logic_error&) {
            throw FileError("recent_searches.txt line " + std::to_string(line_number) + " has no account Id");
        }
    }
    return recent;
}

void FileManager::save_recent_searches(const std::map<int, RecentSearches>& recent) const {
    save_text("recent_searches.txt", [&recent](std::ostream& out) {
        for (const auto& entry : recent) {
            if (!entry.second.empty()) {
                out << entry.first << '\t' << entry.second << '\n';
            }
        }
    });
}

Array<Report> FileManager::load_reports() const {
    Array<Report> reports;
    if (!exists("reports.txt")) {
        return reports;
    }
    std::ifstream in(path_of("reports.txt"));
    std::string line;
    int line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        const std::string trimmed = TextParser::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;  // the heading line
        }
        std::istringstream text(line);
        Report report;
        if (!(text >> report)) {  // Report reads its own line
            throw FileError("reports.txt line " + std::to_string(line_number) + " is damaged");
        }
        reports.push_back(report);
    }
    return reports;
}

void FileManager::save_reports(const Array<Report>& reports) const {
    save_text("reports.txt", [&reports](std::ostream& out) {
        out << "# FASTagram report queue: id, post, reporter, reason, time (seconds)\n";
        for (const Report& report : reports) {
            out << report << '\n';
        }
    });
}

void FileManager::append_log(const std::string& line) const {
    ensure_folder();
    std::ofstream out(path_of("activity.log"), std::ios::app);
    if (out) {
        out << line << '\n';
    }
}

Array<std::string> FileManager::read_log() const {
    Array<std::string> lines;
    std::ifstream in(path_of("activity.log"));
    std::string line;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }
    return lines;
}

std::string FileManager::export_profile(const Profile& profile) const {
    const std::string name = "export_" + profile.account().username() + ".txt";
    save_text(name, [&profile](std::ostream& out) { out << profile; });
    return path_of(name);
}
