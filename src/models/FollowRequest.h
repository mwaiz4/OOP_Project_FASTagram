#pragma once

#include "core/Serializable.h"
#include "core/Time.h"

#include <cstdint>

// A request to follow a private account (R6). It moves Pending -> Accepted or
// Pending -> Declined and only in that order: the state changes through
// accept() and decline(), never by writing a raw value.
class FollowRequest : public Serializable {
public:
    enum class State : std::uint8_t { Pending = 1, Accepted = 2, Declined = 3 };

    FollowRequest();
    FollowRequest(int from_id, int to_id, const Time& created);

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    int from_id() const;
    int to_id() const;
    const Time& created() const;
    State state() const;
    bool is_pending() const;

    void accept();   // throws ValidationError unless pending
    void decline();  // throws ValidationError unless pending

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int id_;
    int from_id_;
    int to_id_;
    Time created_;
    State state_;
    static int next_id_;
};
