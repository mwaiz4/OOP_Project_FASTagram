#include "core/Match.h"

Match::Match() : strength_(Strength::None) {}
Match::Match(Strength strength) : strength_(strength) {}

Match::Strength Match::strength() const { return strength_; }
bool Match::found() const { return strength_ != Strength::None; }

Match Match::best(const Match& a, const Match& b) { return a < b ? b : a; }

bool operator==(const Match& lhs, const Match& rhs) { return lhs.strength_ == rhs.strength_; }
bool operator!=(const Match& lhs, const Match& rhs) { return !(lhs == rhs); }
bool operator<(const Match& lhs, const Match& rhs) {
    return static_cast<int>(lhs.strength_) < static_cast<int>(rhs.strength_);
}
bool operator>(const Match& lhs, const Match& rhs) { return rhs < lhs; }
