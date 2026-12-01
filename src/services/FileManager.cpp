#include "services/FileManager.h"

#include "core/FileError.h"
#include "core/TextParser.h"
#include "models/Account.h"
#include "models/Profile.h"
#include "models/StudentAccount.h"

#include <filesystem>
#include <fstream>
#include <sstream>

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

void FileManager::save_binary(const std::string& name, const Writer& writer) const {
    ensure_folder();
    const std::string final_path = path_of(name);
    const std::string temp_path = final_path + ".tmp";
    {
        std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw FileError("Cannot write " + name);
        }
        try {
            writer(out);
        } catch (const std::exception& error) {
            throw FileError("Cannot save " + name + ": " + error.what());
        }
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
    std::ifstream in(path_of(name), std::ios::binary);
    if (!in) {
        throw FileError("Cannot open " + name);
    }
    try {
        reader(in);
    } catch (const FileError&) {
        throw;
    } catch (const std::exception& error) {
        throw FileError(name + " is damaged (" + error.what() + ")");
    }
    // Anything left after the last record means the file is not what we wrote.
    if (in.peek() != std::ifstream::traits_type::eof()) {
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

void FileManager::save_users_index(const std::vector<Account*>& accounts) const {
    save_text("users_index.txt", [&accounts](std::ostream& out) {
        out << "# username roll_number id\n";
        for (const Account* account : accounts) {
            const auto* student = dynamic_cast<const StudentAccount*>(account);
            out << account->username() << ' '
                << (student != nullptr ? student->roll_number().str() : "-") << ' '
                << account->id() << '\n';
        }
    });
}

std::map<std::string, std::vector<int>> FileManager::load_tags() const {
    std::map<std::string, std::vector<int>> tags;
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
        std::vector<int>& ids = tags[TextParser::lower(tag.substr(1))];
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

void FileManager::save_tags(const std::map<std::string, std::vector<int>>& tags) const {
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

void FileManager::append_log(const std::string& line) const {
    ensure_folder();
    std::ofstream out(path_of("activity.log"), std::ios::app);
    if (out) {
        out << line << '\n';
    }
}

std::vector<std::string> FileManager::read_log() const {
    std::vector<std::string> lines;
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
