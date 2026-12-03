#include "core/SearchTerm.h"

#include "core/TextParser.h"

SearchTerm::SearchTerm() = default;

SearchTerm::SearchTerm(const std::string& typed) : text_(TextParser::lower(TextParser::trim(typed))) {
    while (!text_.empty() && (text_[0] == '@' || text_[0] == '#')) {
        text_.erase(0, 1);
    }
}

bool SearchTerm::empty() const { return text_.empty(); }
const std::string& SearchTerm::text() const { return text_; }

Match SearchTerm::match(const std::string& field) const {
    if (text_.empty()) {
        return Match();
    }
    const std::string value = TextParser::lower(field);
    if (value == text_) {
        return Match(Match::Strength::Exact);
    }
    if (value.rfind(text_, 0) == 0) {
        return Match(Match::Strength::StartsWith);
    }
    if (value.find(text_) != std::string::npos) {
        return Match(Match::Strength::Contains);
    }
    return Match();
}

bool operator==(const SearchTerm& term, const std::string& field) { return term.match(field).found(); }
bool operator==(const std::string& field, const SearchTerm& term) { return term == field; }
bool operator!=(const SearchTerm& term, const std::string& field) { return !(term == field); }
bool operator!=(const std::string& field, const SearchTerm& term) { return !(term == field); }

bool operator==(const SearchTerm& lhs, const SearchTerm& rhs) { return lhs.text_ == rhs.text_; }
bool operator!=(const SearchTerm& lhs, const SearchTerm& rhs) { return !(lhs == rhs); }
