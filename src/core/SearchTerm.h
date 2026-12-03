#pragma once

#include "core/Match.h"

#include <string>

// What the user typed into a search box, normalised once: trimmed, lower
// case, without a leading @ or #. A value class (Q1): every search box builds
// one and compares fields with it through its operators, so the matching rule
// is written once here and no screen duplicates it.
//
//   SearchTerm term("@Ay");
//   term == "ayesha"     // true: the field contains the term
//   term.match("ayesha") // Match(StartsWith), ranked with Match's <
class SearchTerm {
public:
    SearchTerm();
    explicit SearchTerm(const std::string& typed);

    bool empty() const;
    const std::string& text() const;  // the normalised term

    // How well a field matches: Exact, StartsWith, Contains or None.
    // An empty term matches nothing.
    Match match(const std::string& field) const;

    // A field "equals" a term when the term is found in it at all.
    friend bool operator==(const SearchTerm& term, const std::string& field);
    friend bool operator==(const std::string& field, const SearchTerm& term);
    friend bool operator!=(const SearchTerm& term, const std::string& field);
    friend bool operator!=(const std::string& field, const SearchTerm& term);

    // Terms compare by their normalised text (recent-search history, Q3).
    friend bool operator==(const SearchTerm& lhs, const SearchTerm& rhs);
    friend bool operator!=(const SearchTerm& lhs, const SearchTerm& rhs);

private:
    std::string text_;
};
