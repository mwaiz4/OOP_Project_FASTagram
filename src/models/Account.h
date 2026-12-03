#pragma once

#include "core/PasswordHash.h"
#include "core/Serializable.h"
#include "core/Time.h"

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include "core/Array.h"

class RollNumber;

// The type tag written in front of each account in users.dat.
enum class AccountType : std::uint8_t {
    Student = 1,
    Faculty = 2,
    Society = 3,
    Admin = 4,
    Bot = 5,
    Remote = 6
};

// The root of the project (section 6.1). Every rule about an account lives
// inside this class: the data is private, the constructor establishes the
// invariants and every setter validates, so no screen can create or leave an
// invalid account (A1, A4). The four account kinds and the bot derive from it
// and answer permission questions in their own way (A3, P5).
class Account : public Serializable {
public:
    // Factory (D1): turns the type tag of a users.dat record into the right
    // derived class; the empty object then reads the rest itself. Caller owns
    // the result. Throws std::runtime_error on an unknown tag (damaged file).
    static Account* create(std::uint8_t type_tag);

    static constexpr std::size_t kMinUsername = 3;
    static constexpr std::size_t kMaxUsername = 20;
    static constexpr std::size_t kMaxDisplayName = 40;
    static constexpr std::size_t kMinPassword = 6;
    static constexpr std::size_t kMaxBio = 150;

    Account();  // empty account, filled by read()
    Account(const std::string& username, const std::string& display_name,
            const std::string& password);
    ~Account() override;

    Account(const Account&) = delete;
    Account& operator=(const Account&) = delete;

    // Ids come from a class-wide counter (D1).
    static void set_next_id(int next_id);
    static int peek_next_id();

    // ----- Identity -----
    int id() const;
    const std::string& username() const;
    const std::string& display_name() const;
    const std::string& bio() const;
    const std::string& avatar() const;  // image name, empty = initials
    bool is_private() const;
    const Time& created() const;

    void set_display_name(const std::string& display_name);
    void set_bio(const std::string& bio);
    void set_avatar(const std::string& avatar);
    void set_private(bool is_private);

    bool check_password(const std::string& password) const;
    // True for a hash saved before B6 (FNV-1a); it is replaced by a strong
    // one the next time the right password is given.
    bool password_needs_upgrade() const;
    // Re-hashes with PBKDF2 when the password is right. Returns true if done.
    bool upgrade_password(const std::string& password);
    void change_password(const std::string& old_password, const std::string& new_password);

    static std::string normalise_username(const std::string& username);
    static void validate_username(const std::string& username);
    static void validate_display_name(const std::string& display_name);
    static void validate_password(const std::string& password);

    // ----- Social graph (R2, R4) -----
    const Array<int>& followers() const;
    const Array<int>& following() const;
    const Array<int>& blocked() const;
    const Array<int>& muted() const;
    const Array<int>& restricted() const;
    int follower_count() const;
    int following_count() const;
    bool is_following(int account_id) const;
    bool is_followed_by(int account_id) const;
    bool has_blocked(int account_id) const;
    bool has_muted(int account_id) const;
    bool has_restricted(int account_id) const;

    // One call updates both accounts, so a follow can never exist on one side only.
    static void follow(Account& follower, Account& target);
    static void unfollow(Account& follower, Account& target);
    // Blocking also ends any follow between the two, in both directions.
    static void block(Account& blocker, Account& target);
    static void unblock(Account& blocker, Account& target);

    void set_muted(int account_id, bool muted);
    void set_restricted(int account_id, bool restricted);
    void forget(int account_id);  // the other account was deleted

    // ----- The one visibility rule (A5, R4) -----
    // True when either account has blocked the other.
    bool is_hidden_from(const Account* viewer) const;
    // True when the viewer may see this account's posts.
    bool content_visible_to(const Account* viewer) const;

    // ----- Streaks (X8) -----
    void record_post(const Time& when);
    int current_streak(const Time& now) const;
    int best_streak() const;

    // ----- Polymorphic behaviour (A3, P5) -----
    virtual AccountType type() const = 0;
    virtual std::string badge() const = 0;      // "Student", "Faculty", ...
    virtual std::string subtitle() const;       // shown under the name
    virtual bool can_post_notice() const;
    virtual bool can_delete_post(int author_id) const;
    virtual bool can_delete_comment(int comment_author_id, int post_author_id) const;
    virtual bool is_bot() const;
    // A person on another computer (B2): their messages travel over the network.
    virtual bool is_remote() const;
    // False for accounts nobody may sign in as here (a remote person).
    virtual bool can_sign_in() const;
    // May read and act on the report queue (I5). Only an Admin.
    virtual bool can_review_reports() const;
    // True for accounts that own a society page with members (X5). A name
    // click asks this instead of checking the account's type.
    virtual bool has_society_page() const;
    // The text shown under the name on the account's own page: the bio by
    // default, a society's description for a society.
    virtual std::string page_description() const;
    // True when this account carries that roll number (X1, Q1). Only a
    // student has one, so search asks every account instead of casting.
    virtual bool has_roll_number(const RollNumber& roll) const;
    // The roll number as text for users_index.txt; "-" for non-students.
    virtual std::string roll_number_text() const;

    // The manager writes the type tag; the account writes the rest. Follow
    // lists are not written here: they live in follows.dat.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:

    int id_;
    std::string username_;
    std::string display_name_;
    PasswordHash password_;  // salted PBKDF2-SHA256, never the password (B6)
    std::string bio_;
    std::string avatar_;
    bool private_;
    Time created_;
    int streak_;
    int best_streak_;
    long long last_post_day_;

    Array<int> followers_;
    Array<int> following_;
    Array<int> blocked_;
    Array<int> muted_;
    Array<int> restricted_;

    static int next_id_;
};
