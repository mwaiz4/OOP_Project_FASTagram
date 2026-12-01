#include "models/FollowRequest.h"

#include "core/BinaryIO.h"
#include "core/ValidationError.h"

#include <stdexcept>

int FollowRequest::next_id_ = 1;

FollowRequest::FollowRequest()
    : id_(0), from_id_(0), to_id_(0), created_(0), state_(State::Pending) {}

FollowRequest::FollowRequest(int from_id, int to_id, const Time& created)
    : id_(0), from_id_(from_id), to_id_(to_id), created_(created), state_(State::Pending) {
    if (from_id <= 0 || to_id <= 0 || from_id == to_id) {
        throw ValidationError("Invalid follow request");
    }
    id_ = next_id_++;
}

void FollowRequest::set_next_id(int next_id) { next_id_ = next_id < 1 ? 1 : next_id; }
int FollowRequest::peek_next_id() { return next_id_; }

int FollowRequest::id() const { return id_; }
int FollowRequest::from_id() const { return from_id_; }
int FollowRequest::to_id() const { return to_id_; }
const Time& FollowRequest::created() const { return created_; }
FollowRequest::State FollowRequest::state() const { return state_; }
bool FollowRequest::is_pending() const { return state_ == State::Pending; }

void FollowRequest::accept() {
    if (state_ != State::Pending) {
        throw ValidationError("Only a pending request can be accepted");
    }
    state_ = State::Accepted;
}

void FollowRequest::decline() {
    if (state_ != State::Pending) {
        throw ValidationError("Only a pending request can be declined");
    }
    state_ = State::Declined;
}

void FollowRequest::write(std::ostream& out) const {
    BinaryIO::write_i32(out, id_);
    BinaryIO::write_i32(out, from_id_);
    BinaryIO::write_i32(out, to_id_);
    created_.write(out);
    BinaryIO::write_u8(out, static_cast<std::uint8_t>(state_));
}

void FollowRequest::read(std::istream& in) {
    id_ = BinaryIO::read_i32(in);
    from_id_ = BinaryIO::read_i32(in);
    to_id_ = BinaryIO::read_i32(in);
    created_.read(in);
    const std::uint8_t state = BinaryIO::read_u8(in);
    if (id_ <= 0 || from_id_ <= 0 || to_id_ <= 0 || state < 1 || state > 3) {
        throw std::runtime_error("Damaged follow request record");
    }
    state_ = static_cast<State>(state);
}
