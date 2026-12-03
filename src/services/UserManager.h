#pragma once

#include <string>
#include "core/Array.h"

class Account;
class BotAccount;
class EventBus;
class FacultyAccount;
class FileManager;
class FollowRequest;
class RollNumber;
class SocietyAccount;
class StudentAccount;
class Time;

enum class FollowResult { Followed, Requested, AlreadyFollowing, AlreadyRequested };

// Owns every account and follow request, and keeps the social graph
// consistent (A1-A7, R2, R4, R6). Saved to users.dat, follows.dat and
// users_index.txt.
class UserManager {
public:
    explicit UserManager(EventBus& events);
    ~UserManager();

    // UserManager owns the accounts it holds and deletes them.
    UserManager(const UserManager&) = delete;
    UserManager& operator=(const UserManager&) = delete;

    // ----- Accounts (A1, A3, X1) -----
    StudentAccount* sign_up_student(const std::string& username, const std::string& display_name,
                                    const std::string& password, const std::string& roll_number);
    FacultyAccount* sign_up_faculty(const std::string& username, const std::string& display_name,
                                    const std::string& password, const std::string& department);
    SocietyAccount* sign_up_society(const std::string& username, const std::string& display_name,
                                    const std::string& password, const std::string& description);
    // Takes ownership of an account built elsewhere (sample data, admin, bot).
    Account* add(Account* account);

    // Throws ValidationError("Wrong username or password").
    // Checks the password; a hash saved before B6 is upgraded on the way.
    Account* log_in(const std::string& username, const std::string& password);

    Account* find(int account_id) const;
    Account* find_by_username(const std::string& username) const;
    // The account standing for a person on another computer (B2), created the
    // first time they connect. Returns its Id.
    int ensure_remote(const std::string& remote_username, const std::string& display_name, const std::string& host);
    const Array<Account*>& all() const;
    BotAccount* bot() const;
    bool is_username_taken(const std::string& username) const;
    bool is_roll_number_taken(const RollNumber& roll_number) const;
    std::string name_of(int account_id) const;  // display name, or "Deleted user"

    // ----- Profile (A4, A5) -----
    void edit_profile(int account_id, const std::string& display_name, const std::string& bio,
                      const std::string& avatar);
    void set_private(int account_id, bool is_private);  // going public accepts pending requests
    void record_post(int account_id, const Time& when);

    // ----- Follow graph (R2, R6) -----
    FollowResult follow(int follower_id, int target_id);
    void unfollow(int follower_id, int target_id);
    bool has_pending_request(int from_id, int to_id) const;
    bool cancel_request(int from_id, int to_id);
    Array<FollowRequest*> pending_requests_for(int account_id) const;
    void accept_request(int request_id, int acting_id);
    void decline_request(int request_id, int acting_id);
    Array<Account*> followers_of(int account_id) const;
    Array<Account*> following_of(int account_id) const;

    // ----- Block, mute, restrict (R4) -----
    void block(int blocker_id, int target_id);
    void unblock(int blocker_id, int target_id);
    void set_muted(int account_id, int target_id, bool muted);
    void set_restricted(int account_id, int target_id, bool restricted);

    // ----- The visibility rule, asked by every screen (A5, R4) -----
    bool can_see_content(int viewer_id, int owner_id) const;
    bool are_hidden(int a_id, int b_id) const;

    // ----- Delete (A6) -----
    // Announces AccountDeleted first so every other manager removes what the
    // account owned, then removes it from everyone's lists and deletes it.
    void delete_account(int account_id);

    // ----- Files (D1) -----
    int revision() const;  // changes whenever anything changes
    bool is_changed() const;
    void mark_changed();
    void save(const FileManager& files);
    void load(const FileManager& files);

private:
    Account* require(int account_id) const;
    void check_new_username(const std::string& username) const;
    Account* register_account(Account* account);
    FollowRequest* find_request(int request_id) const;
    void clear();

    EventBus& events_;
    Array<Account*> accounts_;        // owned
    Array<FollowRequest*> requests_;  // owned
    bool changed_;
    int revision_;
};
