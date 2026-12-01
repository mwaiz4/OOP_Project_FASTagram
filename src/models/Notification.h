#pragma once

#include "core/Serializable.h"
#include "core/Time.h"

#include <cstdint>
#include <string>

// Where a notification leads when it is clicked (N1).
struct NotificationTarget {
    enum class Kind { None, Post, Profile, Chat, FollowRequests, CampusBoard };
    Kind kind = Kind::None;
    int id = 0;
};

enum class NotificationKind : std::uint8_t {
    Like = 1,
    Comment = 2,
    Follow = 3,
    FollowRequest = 4,
    FollowAccepted = 5,
    Notice = 6
};

// The abstract base of every notification (N1). The list holds one family;
// each kind writes its own sentence and decides where its click leads.
class Notification : public Serializable {
public:
    // Factory (D1): turns the type tag of a saved notification into the
    // right derived class. Caller owns the result.
    static Notification* create(std::uint8_t type_tag);

    Notification();
    Notification(int recipient_id, int actor_id, const Time& created);
    ~Notification() override;

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    int recipient_id() const;
    int actor_id() const;
    const Time& created() const;
    bool is_read() const;
    bool mark_read();  // true if it was unread

    virtual NotificationKind kind() const = 0;
    virtual std::string describe(const std::string& actor_name) const = 0;
    virtual NotificationTarget target() const = 0;
    virtual int post_id() const;  // 0 when it is not about a post

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int id_;
    int recipient_id_;
    int actor_id_;
    Time created_;
    bool read_;
    static int next_id_;
};
