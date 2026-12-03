#include "models/RecentSearches.h"

#include <istream>
#include <ostream>
#include <string>

void RecentSearches::add(const SearchTerm& term) {
    if (term.empty()) {
        return;
    }
    for (std::size_t i = 0; i < terms_.size(); ++i) {
        if (terms_[i] == term) {
            terms_.erase(terms_.begin() + i);  // moves to the front below
            break;
        }
    }
    terms_.insert(terms_.begin(), term);
    while (terms_.size() > kLimit) {
        terms_.pop_back();  // the bound: the oldest search goes
    }
}

void RecentSearches::remove(std::size_t index) {
    if (index < terms_.size()) {
        terms_.erase(terms_.begin() + index);
    }
}

void RecentSearches::clear() { terms_.clear(); }
std::size_t RecentSearches::size() const { return terms_.size(); }
bool RecentSearches::empty() const { return terms_.empty(); }
const SearchTerm& RecentSearches::operator[](std::size_t index) const { return terms_.at(index); }
const Array<SearchTerm>& RecentSearches::terms() const { return terms_; }

std::ostream& operator<<(std::ostream& out, const RecentSearches& recent) {
    for (std::size_t i = 0; i < recent.terms_.size(); ++i) {
        if (i > 0) {
            out << '\t';
        }
        out << recent.terms_[i].text();
    }
    return out;
}

// Reads the rest of one line: tab-separated terms, newest first.
std::istream& operator>>(std::istream& in, RecentSearches& recent) {
    recent.clear();
    std::string line;
    std::getline(in, line);
    Array<SearchTerm> loaded;
    std::size_t start = 0;
    while (start <= line.size()) {
        const std::size_t tab = line.find('\t', start);
        const std::string word = line.substr(start, tab == std::string::npos ? std::string::npos : tab - start);
        const SearchTerm term(word);
        if (!term.empty() && loaded.size() < RecentSearches::kLimit) {
            loaded.push_back(term);
        }
        if (tab == std::string::npos) {
            break;
        }
        start = tab + 1;
    }
    recent.terms_ = loaded;
    return in;
}
