#include "models/FilterChain.h"

#include "core/Picture.h"
#include "models/BlurFilter.h"
#include "models/BrightnessFilter.h"
#include "models/ContrastFilter.h"
#include "models/GrayscaleFilter.h"

#include <stdexcept>

FilterChain::FilterChain() = default;

FilterChain::~FilterChain() {
    clear();
}

FilterChain::FilterChain(const FilterChain& other) {
    try {
        for (const Filter* filter : other.filters_) {
            filters_.push_back(filter->clone());
        }
    } catch (...) {
        clear();
        throw;
    }
}

FilterChain& FilterChain::operator=(const FilterChain& other) {
    if (this != &other) {
        FilterChain copy(other);
        filters_.swap(copy.filters_);  // copy's destructor deletes our old filters
    }
    return *this;
}

FilterChain& FilterChain::add(Filter* filter) {
    if (filter == nullptr) {
        throw std::invalid_argument("Filter is missing");
    }
    filters_.push_back(filter);
    return *this;
}

FilterChain& FilterChain::grayscale(float strength) { return add(new GrayscaleFilter(strength)); }
FilterChain& FilterChain::brightness(float strength) { return add(new BrightnessFilter(strength)); }
FilterChain& FilterChain::contrast(float strength) { return add(new ContrastFilter(strength)); }
FilterChain& FilterChain::blur(float strength) { return add(new BlurFilter(strength)); }

void FilterChain::remove_at(std::size_t index) {
    if (index >= filters_.size()) {
        throw std::out_of_range("No filter at that position");
    }
    delete filters_[index];
    filters_.erase(filters_.begin() + static_cast<std::ptrdiff_t>(index));
}

void FilterChain::clear() {
    for (Filter* filter : filters_) {
        delete filter;
    }
    filters_.clear();
}

std::size_t FilterChain::size() const { return filters_.size(); }
bool FilterChain::empty() const { return filters_.empty(); }

Filter& FilterChain::operator[](std::size_t index) {
    if (index >= filters_.size()) {
        throw std::out_of_range("No filter at that position");
    }
    return *filters_[index];
}

const Filter& FilterChain::operator[](std::size_t index) const {
    if (index >= filters_.size()) {
        throw std::out_of_range("No filter at that position");
    }
    return *filters_[index];
}

Picture FilterChain::apply(const Picture& source) const {
    Picture result(source);  // deep copy
    for (const Filter* filter : filters_) {
        (*filter)(result);
    }
    return result;
}
