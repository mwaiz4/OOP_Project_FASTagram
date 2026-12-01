#pragma once

#include <string>

// What the user typed into a search box, normalised once (Q1). It scores how
// well a field matches; screens never write their own matching rules.
class SearchQuery {
public:
    explicit SearchQuery(const std::string& text);

    const std::string& text() const;  // trimmed, lower case, no leading @ or #
    bool empty() const;

    // 3 = exact, 2 = starts with, 1 = contains, 0 = no match.
    int score(const std::string& field) const;

    friend bool operator==(const SearchQuery& lhs, const SearchQuery& rhs);
    friend bool operator!=(const SearchQuery& lhs, const SearchQuery& rhs);

private:
    std::string text_;
};
