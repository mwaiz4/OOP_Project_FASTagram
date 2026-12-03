#pragma once

#include "core/Config.h"
#include "models/RecentSearches.h"
#include "models/Report.h"

#include <functional>
#include <iosfwd>
#include <map>
#include <string>
#include "core/Array.h"

class Account;
class Profile;

// Owns the data folder and every file format of the program (D1, D2, D3).
// Managers hand it a function that writes or reads their records; no screen
// ever touches a file directly.
//
// Binary files: written to "<name>.tmp" first and then renamed over the old
// file, so a crash while saving cannot destroy the previous data. Their bytes
// are encrypted and signed by a DataCipher (B7) with the key in data.key,
// which Windows protects for the signed-in user. Files saved by older
// versions, still in plain "FTG1" form, are read and then saved encrypted.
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

    void save_users_index(const Array<Account*>& accounts) const;

    std::map<std::string, Array<int>> load_tags() const;  // FileError when damaged
    void save_tags(const std::map<std::string, Array<int>>& tags) const;

    // recent_searches.txt: "<account id><TAB><term><TAB><term>..." (Q3).
    std::map<int, RecentSearches> load_recent_searches() const;  // FileError when damaged
    void save_recent_searches(const std::map<int, RecentSearches>& recent) const;

    // reports.txt: the Admin's report queue, one Report per line (I5).
    Array<Report> load_reports() const;  // FileError when damaged
    void save_reports(const Array<Report>& reports) const;

    void append_log(const std::string& line) const;
    Array<std::string> read_log() const;

    // Writes export_<username>.txt and returns its path (D5).
    std::string export_profile(const Profile& profile) const;

private:
    // The 32-byte data key: read from data.key, or made and stored there the
    // first time a file is saved. Throws FileError when it cannot be opened.
    const std::string& data_key(bool create) const;
    void save_text(const std::string& name, const Writer& writer) const;
    void replace_file(const std::string& temp_path, const std::string& final_path) const;

    std::string data_dir_;
    mutable std::string key_;  // cached data key (empty until first needed)
};
