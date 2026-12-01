#pragma once

#include <cstddef>
#include <vector>

class Filter;
class Picture;

// A stack of filters applied in order (C4). Calls chain through *this:
//     chain.grayscale(1.0f).brightness(0.2f);
// The chain owns its filters, so it follows the rule of three: copying
// clones every filter, and the destructor deletes them.
class FilterChain {
public:
    FilterChain();
    ~FilterChain();
    FilterChain(const FilterChain& other);
    FilterChain& operator=(const FilterChain& other);

    FilterChain& add(Filter* filter);  // takes ownership
    FilterChain& grayscale(float strength = 1.0f);
    FilterChain& brightness(float strength);
    FilterChain& contrast(float strength);
    FilterChain& blur(float strength);

    void remove_at(std::size_t index);
    void clear();
    std::size_t size() const;
    bool empty() const;
    Filter& operator[](std::size_t index);
    const Filter& operator[](std::size_t index) const;

    // Works on a deep copy; the source picture is never changed.
    Picture apply(const Picture& source) const;

private:
    std::vector<Filter*> filters_;  // owned
};
