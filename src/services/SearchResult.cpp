#include "services/SearchResult.h"

#include "models/Account.h"

SearchResult::SearchResult(Account* account, int score)
    : account_(account), score_(score) {}

Account* SearchResult::account() const { return account_; }
int SearchResult::score() const { return score_; }

bool operator<(const SearchResult& lhs, const SearchResult& rhs) {
    if (lhs.score_ != rhs.score_) {
        return lhs.score_ > rhs.score_;
    }
    return lhs.account_->username() < rhs.account_->username();
}
