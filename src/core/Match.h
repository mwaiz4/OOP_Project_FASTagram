#pragma once

// How well one field matched a search (Q1). A small value class: matches are
// ranked with its comparison operators, so the search engine sorts results
// with < instead of comparing raw scores, and no screen invents its own
// ranking.
class Match {
public:
    enum class Strength { None = 0, Contains = 1, StartsWith = 2, Exact = 3 };

    Match();  // no match
    explicit Match(Strength strength);

    Strength strength() const;
    bool found() const;  // anything better than None

    // The better of two matches (a person matches by username or by name).
    static Match best(const Match& a, const Match& b);

    friend bool operator==(const Match& lhs, const Match& rhs);
    friend bool operator!=(const Match& lhs, const Match& rhs);
    friend bool operator<(const Match& lhs, const Match& rhs);  // weaker < stronger
    friend bool operator>(const Match& lhs, const Match& rhs);

private:
    Strength strength_;
};
