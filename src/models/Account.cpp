#include "models/Account.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/PermissionError.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"
#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/RemoteAccount.h"
#include "models/FacultyAccount.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

namespace {

bool contains(const Array<int>& list, int value) {
    return std::find(list.begin(), list.end(), value) != list.end();
}

void add_unique(Array<int>& list, int value) {
    if (!contains(list, value)) {
        list.push_back(value);
    }
}

void remove_value(Array<int>& list, int value) {
    list.erase(std::remove(list.begin(), list.end(), value), list.end());
}

} // namespace

int Account::next_id_ = 1;

Account::Account()
    : id_(0), private_(false), created_(0), streak_(0), best_streak_(0), last_post_day_(0) {}

Account::Account(const std::string& username, const std::string& display_name,
                 const std::string& password)
    : Account() {
    const std::string clean_username = normalise_username(username);
    const std::string clean_name = TextParser::trim(display_name);
    validate_username(clean_username);
    validate_display_name(clean_name);
    validate_password(password);

    // Only take an Id once every rule has passed.
    id_ = next_id_++;
    username_ = clean_username;
    display_name_ = clean_name;
    password_ = PasswordHash::create(password);
    created_ = Time::now();
}

Account::~Account() = default;

void Account::set_next_id(int next_id) {
    if (next_id < 1) {
        throw std::invalid_argument("Next account ID must be positive");
    }
    next_id_ = next_id;
}

int Account::peek_next_id() { return next_id_; }

int Account::id() const { return id_; }
const std::string& Account::username() const { return username_; }
const std::string& Account::display_name() const { return display_name_; }
const std::string& Account::bio() const { return bio_; }
const std::string& Account::avatar() const { return avatar_; }
bool Account::is_private() const { return private_; }
const Time& Account::created() const { return created_; }

void Account::set_display_name(const std::string& display_name) {
    const std::string clean = TextParser::trim(display_name);
    validate_display_name(clean);
    display_name_ = clean;
}

void Account::set_bio(const std::string& bio) {
    const std::string clean = TextParser::trim(bio);
    if (clean.size() > kMaxBio) {
        throw ValidationError("Bio can be at most " + std::to_string(kMaxBio) + " characters");
    }
    bio_ = clean;
}

void Account::set_avatar(const std::string& avatar) {
    if (avatar.find("..") != std::string::npos) {
        throw ValidationError("Invalid avatar name");
    }
    avatar_ = avatar;
}

void Account::set_private(bool is_private) { private_ = is_private; }

bool Account::check_password(const std::string& password) const {
    return password_.matches(password, username_);
}

bool Account::password_needs_upgrade() const { return password_.is_legacy(); }

bool Account::upgrade_password(const std::string& password) {
    if (!password_.is_legacy() || !check_password(password)) {
        return false;
    }
    password_ = PasswordHash::create(password);
    return true;
}

void Account::change_password(const std::string& old_password, const std::string& new_password) {
    if (!check_password(old_password)) {
        throw ValidationError("The current password is wrong");
    }
    validate_password(new_password);
    password_ = PasswordHash::create(new_password);
}

std::string Account::normalise_username(const std::string& username) {
    std::string clean = TextParser::lower(TextParser::trim(username));
    if (!clean.empty() && clean[0] == '@') {
        clean.erase(0, 1);
    }
    return clean;
}

void Account::validate_username(const std::string& username) {
    if (username.empty()) {
        throw ValidationError("Username cannot be empty");
    }
    if (username.size() < kMinUsername || username.size() > kMaxUsername) {
        throw ValidationError("Username must be 3 to 20 characters");
    }
    if (!std::isalpha(static_cast<unsigned char>(username[0]))) {
        throw ValidationError("Username must start with a letter");
    }
    for (char c : username) {
        const bool ok = std::islower(static_cast<unsigned char>(c)) ||
                        std::isdigit(static_cast<unsigned char>(c)) || c == '_' || c == '.';
        if (!ok) {
            throw ValidationError("Username may use only a-z, 0-9, '.' and '_'");
        }
    }
}

void Account::validate_display_name(const std::string& display_name) {
    if (display_name.empty()) {
        throw ValidationError("Display name cannot be empty");
    }
    if (display_name.size() > kMaxDisplayName) {
        throw ValidationError("Display name can be at most 40 characters");
    }
}

void Account::validate_password(const std::string& password) {
    if (password.empty()) {
        throw ValidationError("Password cannot be empty");
    }
    if (password.size() < kMinPassword) {
        throw ValidationError("Password must be at least 6 characters");
    }
}

// ----- Social graph -----

const Array<int>& Account::followers() const { return followers_; }
const Array<int>& Account::following() const { return following_; }
const Array<int>& Account::blocked() const { return blocked_; }
const Array<int>& Account::muted() const { return muted_; }
const Array<int>& Account::restricted() const { return restricted_; }
int Account::follower_count() const { return static_cast<int>(followers_.size()); }
int Account::following_count() const { return static_cast<int>(following_.size()); }
bool Account::is_following(int account_id) const { return contains(following_, account_id); }
bool Account::is_followed_by(int account_id) const { return contains(followers_, account_id); }
bool Account::has_blocked(int account_id) const { return contains(blocked_, account_id); }
bool Account::has_muted(int account_id) const { return contains(muted_, account_id); }
bool Account::has_restricted(int account_id) const { return contains(restricted_, account_id); }

void Account::follow(Account& follower, Account& target) {
    if (follower.id_ == target.id_) {
        throw ValidationError("You cannot follow yourself");
    }
    if (follower.has_blocked(target.id_) || target.has_blocked(follower.id_)) {
        throw PermissionError("You cannot follow this account");
    }
    add_unique(follower.following_, target.id_);
    add_unique(target.followers_, follower.id_);
}

void Account::unfollow(Account& follower, Account& target) {
    remove_value(follower.following_, target.id_);
    remove_value(target.followers_, follower.id_);
}

void Account::block(Account& blocker, Account& target) {
    if (blocker.id_ == target.id_) {
        throw ValidationError("You cannot block yourself");
    }
    add_unique(blocker.blocked_, target.id_);
    unfollow(blocker, target);
    unfollow(target, blocker);
}

void Account::unblock(Account& blocker, Account& target) {
    remove_value(blocker.blocked_, target.id_);
}

void Account::set_muted(int account_id, bool muted) {
    if (account_id == id_) {
        throw ValidationError("You cannot mute yourself");
    }
    if (muted) {
        add_unique(muted_, account_id);
    } else {
        remove_value(muted_, account_id);
    }
}

void Account::set_restricted(int account_id, bool restricted) {
    if (account_id == id_) {
        throw ValidationError("You cannot restrict yourself");
    }
    if (restricted) {
        add_unique(restricted_, account_id);
    } else {
        remove_value(restricted_, account_id);
    }
}

void Account::forget(int account_id) {
    remove_value(followers_, account_id);
    remove_value(following_, account_id);
    remove_value(blocked_, account_id);
    remove_value(muted_, account_id);
    remove_value(restricted_, account_id);
}

bool Account::is_hidden_from(const Account* viewer) const {
    if (viewer == nullptr || viewer->id_ == id_) {
        return false;
    }
    return has_blocked(viewer->id_) || viewer->has_blocked(id_);
}

bool Account::content_visible_to(const Account* viewer) const {
    if (viewer != nullptr && viewer->id_ == id_) {
        return true;
    }
    if (is_hidden_from(viewer)) {
        return false;
    }
    if (!private_) {
        return true;
    }
    return viewer != nullptr && is_followed_by(viewer->id_);
}

// ----- Streaks -----

void Account::record_post(const Time& when) {
    const long long day = when.day_number();
    if (streak_ > 0 && day == last_post_day_) {
        return;  // already posted today
    }
    streak_ = (streak_ > 0 && day == last_post_day_ + 1) ? streak_ + 1 : 1;
    best_streak_ = std::max(best_streak_, streak_);
    last_post_day_ = day;
}

int Account::current_streak(const Time& now) const {
    const long long gap = now.day_number() - last_post_day_;
    return (streak_ > 0 && gap <= 1) ? streak_ : 0;
}

int Account::best_streak() const { return best_streak_; }

// ----- Permissions: the defaults, overridden by the account kinds -----

std::string Account::subtitle() const { return "@" + username_; }
bool Account::can_post_notice() const { return false; }
bool Account::can_delete_post(int author_id) const { return author_id == id_; }

bool Account::can_delete_comment(int comment_author_id, int post_author_id) const {
    return comment_author_id == id_ || post_author_id == id_;
}

bool Account::is_bot() const { return false; }
bool Account::is_remote() const { return false; }
bool Account::can_sign_in() const { return true; }
bool Account::can_review_reports() const { return false; }
bool Account::has_society_page() const { return false; }
std::string Account::page_description() const { return bio_; }
bool Account::has_roll_number(const RollNumber& /*roll*/) const { return false; }
std::string Account::roll_number_text() const { return "-"; }

// ----- Files -----

void Account::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_string(out, username_);
    BinaryIO::write_string(out, display_name_);
    BinaryIO::write_string(out, password_.str());
    BinaryIO::write_string(out, bio_);
    BinaryIO::write_string(out, avatar_);
    BinaryIO::write_bool(out, private_);
    created_.write(out);
    BinaryIO::write_i32(out, streak_);
    BinaryIO::write_i32(out, best_streak_);
    BinaryIO::write_i64(out, last_post_day_);
}

void Account::read(std::istream& in) {
    const int id = BinaryIO::read_i32(in);
    std::string username = BinaryIO::read_string(in);
    std::string display_name = BinaryIO::read_string(in);
    std::string hash = BinaryIO::read_string(in);
    std::string bio = BinaryIO::read_string(in);
    std::string avatar = BinaryIO::read_string(in);
    const bool is_private = BinaryIO::read_bool(in);
    Time created;
    created.read(in);
    const int streak = BinaryIO::read_i32(in);
    const int best = BinaryIO::read_i32(in);
    const long long last_day = BinaryIO::read_i64(in);

    // A loaded record must obey the same rules as a new one.
    if (id <= 0 || streak < 0 || best < streak) {
        throw std::runtime_error("Damaged account record");
    }
    PasswordHash password;
    try {
        password = PasswordHash::parse(hash);
    } catch (const std::invalid_argument&) {
        throw std::runtime_error("Damaged password in an account record");
    }
    validate_username(username);
    validate_display_name(display_name);

    id_ = id;
    username_ = username;
    display_name_ = display_name;
    password_ = password;
    set_bio(bio);
    set_avatar(avatar);
    private_ = is_private;
    created_ = created;
    streak_ = streak;
    best_streak_ = best;
    last_post_day_ = last_day;
}

Account* Account::create(std::uint8_t type_tag) {
    switch (static_cast<AccountType>(type_tag)) {
    case AccountType::Student: return new StudentAccount();
    case AccountType::Faculty: return new FacultyAccount();
    case AccountType::Society: return new SocietyAccount();
    case AccountType::Admin: return new AdminAccount();
    case AccountType::Bot: return new BotAccount();
    case AccountType::Remote: return new RemoteAccount();
    }
    throw std::runtime_error("Unknown account type tag " + std::to_string(type_tag));
}
