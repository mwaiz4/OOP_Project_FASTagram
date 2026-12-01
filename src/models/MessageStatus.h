#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>

// The delivery state of a chat message (M3): Sent -> Delivered -> Seen. The
// state only moves forward, and the state (not the screen) decides what is
// drawn under the bubble.
class MessageStatus {
public:
    enum class State : std::uint8_t { Sent = 1, Delivered = 2, Seen = 3 };

    MessageStatus();

    State state() const;
    bool is_seen() const;

    // Moves to a later state. Returns false (and changes nothing) when the
    // message is already at that state or past it.
    bool advance_to(State next);

    std::string label() const;  // "Sent", "Delivered", "Seen"

    void write(std::ostream& out) const;
    void read(std::istream& in);

private:
    State state_;
};
