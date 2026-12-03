#pragma once

#include "core/Array.h"
#include "core/SearchTerm.h"

#include <cstddef>
#include <iosfwd>

// One person's recent searches (Q3, advanced). The history bounds itself: it
// keeps at most kLimit terms, newest first, and adding one more drops the
// oldest, so it can never grow without limit. A repeated search moves to the
// front instead of appearing twice (SearchTerm's ==).
class RecentSearches {
public:
    static constexpr std::size_t kLimit = 8;

    void add(const SearchTerm& term);   // empty terms are ignored
    void remove(std::size_t index);     // out-of-range index does nothing
    void clear();

    std::size_t size() const;
    bool empty() const;
    const SearchTerm& operator[](std::size_t index) const;  // 0 = newest
    const Array<SearchTerm>& terms() const;

    // recent_searches.txt keeps one tab-separated line per account; these
    // write and read the terms of that line.
    friend std::ostream& operator<<(std::ostream& out, const RecentSearches& recent);
    friend std::istream& operator>>(std::istream& in, RecentSearches& recent);

private:
    Array<SearchTerm> terms_;  // newest first, never more than kLimit
};
