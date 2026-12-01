#include "models/MessageStatus.h"

#include "core/BinaryIO.h"

#include <stdexcept>

MessageStatus::MessageStatus()
    : state_(State::Sent) {}

MessageStatus::State MessageStatus::state() const { return state_; }
bool MessageStatus::is_seen() const { return state_ == State::Seen; }

bool MessageStatus::advance_to(State next) {
    if (static_cast<int>(next) <= static_cast<int>(state_)) {
        return false;
    }
    state_ = next;
    return true;
}

std::string MessageStatus::label() const {
    switch (state_) {
    case State::Sent: return "Sent";
    case State::Delivered: return "Delivered";
    case State::Seen: return "Seen";
    }
    return "";
}

void MessageStatus::write(std::ostream& out) const {
    BinaryIO::write_u8(out, static_cast<std::uint8_t>(state_));
}

void MessageStatus::read(std::istream& in) {
    const std::uint8_t value = BinaryIO::read_u8(in);
    if (value < 1 || value > 3) {
        throw std::runtime_error("Damaged message status");
    }
    state_ = static_cast<State>(value);
}
