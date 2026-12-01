#pragma once

class Account;

// One person found by a search, with how well they matched. Results are
// ranked with operator<, so the best match sorts first.
class SearchResult {
public:
    SearchResult(Account* account, int score);

    Account* account() const;
    int score() const;

    // "Comes before": higher score first, then alphabetical by username.
    friend bool operator<(const SearchResult& lhs, const SearchResult& rhs);

private:
    Account* account_;  // not owned
    int score_;
};
