#pragma once

#include "core/Config.h"

#include <functional>
#include <iosfwd>
#include <map>
#include <string>
#include <vector>

class Account;
class Profile;

// Owns the data folder and every file format of the program (D1, D2, D3).
// Managers hand it a function that writes or reads their records; no screen
// ever touches a file directly.
//
// Binary files: written to "<name>.tmp" first and then renamed over the old
// file, so a crash while saving cannot destroy the previous data.
// Text files: config.txt, users_index.txt, tags.txt, activity.log and
// export_<username>.txt, all written through stream insertion.
class FileManager {
public:
    using Writer = std::function<void(std::ostream&)>;
    using Reader = std::function<void(std::istream&)>;

    explicit FileManager(const std::string& data_dir = "data");

    const std::string& data_dir() const;
    std::string path_of(const std::string& name) const;
    bool exists(const std::string& name) const;
    void ensure_folder() const;

    // ----- Binary object files -----
    void save_binary(const std::string& name, const Writer& writer) const;
    // Returns false when the file does not exist yet. Throws FileError naming
    // the file when it is damaged.
    bool load_binary(const std::string& name, const Reader& reader) const;
    // Keeps a damaged file aside as "<name>.damaged" so it is not overwritten.
    void quarantine(const std::string& name) const;

    // ----- Text files -----
    Config load_config() const;  // defaults when missing; FileError when damaged
    void save_config(const Config& config) const;

    void save_users_index(const std::vector<Account*>& accounts) const;

    std::map<std::string, std::vector<int>> load_tags() const;  // FileError when damaged
    void save_tags(const std::map<std::string, std::vector<int>>& tags) const;

    void append_log(const std::string& line) const;
    std::vector<std::string> read_log() const;

    // Writes export_<username>.txt and returns its path (D5).
    std::string export_profile(const Profile& profile) const;

private:
    void save_text(const std::string& name, const Writer& writer) const;
    void replace_file(const std::string& temp_path, const std::string& final_path) const;

    std::string data_dir_;
};
