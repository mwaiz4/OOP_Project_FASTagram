#pragma once

#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <new>
#include <stdexcept>
#include <utility>

// The program's one growable list. Every list in FASTagram is an Array: it
// owns one block of dynamically allocated memory and manages it itself, so
// no other class allocates element buffers by hand.
//
// Memory: the block is taken with ::operator new (raw bytes, no elements
// yet), each element is built in place with placement new and destroyed by
// an explicit destructor call, and the block is returned with
// ::operator delete. Working on raw bytes lets an Array hold types that have
// no default constructor (Chip, IconButton) and move-only types.
//
// Ownership: the Array owns its elements. An Array<Post*> owns only the
// pointers, never the posts they point at; the class holding the Array says
// in its header whether it deletes them.
//
// Rule of five: copying duplicates every element into a new block (deep
// copy), moving steals the block, and the destructor releases it.
//
// Iterators are plain pointers, so the standard algorithms (std::sort,
// std::find, std::remove) work on an Array unchanged.
template <typename T>
class Array {
public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = T*;
    using const_iterator = const T*;
    using reverse_iterator = std::reverse_iterator<T*>;
    using const_reverse_iterator = std::reverse_iterator<const T*>;

    Array() noexcept = default;

    // n value-initialised elements (zeros for numbers).
    explicit Array(size_type n) { resize(n); }

    Array(size_type n, const T& value) { assign(n, value); }

    Array(std::initializer_list<T> values) {
        reserve(values.size());
        for (const T& value : values) {
            push_back(value);
        }
    }

    // Deep copy: a new block with a copy of every element.
    Array(const Array& other) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) {
            new (data_ + i) T(other.data_[i]);
            ++size_;
        }
    }

    // Takes the other block; the other Array is left empty.
    Array(Array&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    // Copy-and-swap: the copy is made first, so a failure leaves *this as it was.
    Array& operator=(const Array& other) {
        if (this != &other) {
            Array copy(other);
            swap(copy);
        }
        return *this;
    }

    Array& operator=(Array&& other) noexcept {
        if (this != &other) {
            release();
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    ~Array() { release(); }

    // ----- Size -----

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    // ----- Element access -----

    T& operator[](size_type index) noexcept { return data_[index]; }
    const T& operator[](size_type index) const noexcept { return data_[index]; }

    // Checked access: throws std::out_of_range for a bad index.
    T& at(size_type index) {
        check(index);
        return data_[index];
    }
    const T& at(size_type index) const {
        check(index);
        return data_[index];
    }

    T& front() noexcept { return data_[0]; }
    const T& front() const noexcept { return data_[0]; }
    T& back() noexcept { return data_[size_ - 1]; }
    const T& back() const noexcept { return data_[size_ - 1]; }

    T* data() noexcept { return data_; }
    const T* data() const noexcept { return data_; }

    // ----- Iteration -----

    iterator begin() noexcept { return data_; }
    iterator end() noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }

    // ----- Changing the contents -----

    // Makes room for at least `wanted` elements without adding any.
    void reserve(size_type wanted) {
        if (wanted <= capacity_) {
            return;
        }
        T* block = static_cast<T*>(::operator new(wanted * sizeof(T)));
        for (size_type i = 0; i < size_; ++i) {
            new (block + i) T(std::move_if_noexcept(data_[i]));
            data_[i].~T();
        }
        ::operator delete(data_);
        data_ = block;
        capacity_ = wanted;
    }

    void push_back(const T& value) { emplace_back(value); }
    void push_back(T&& value) { emplace_back(std::move(value)); }

    // Builds a new last element from the arguments, in place.
    template <typename... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == capacity_) {
            // Build into a temporary first: an argument may refer to an
            // element of this Array, which growing would move.
            T value(std::forward<Args>(args)...);
            grow();
            new (data_ + size_) T(std::move(value));
        } else {
            new (data_ + size_) T(std::forward<Args>(args)...);
        }
        ++size_;
        return back();
    }

    void pop_back() noexcept {
        --size_;
        data_[size_].~T();
    }

    // Inserts before `position`; returns where the new element now is.
    iterator insert(const_iterator position, T value) {
        const size_type index = static_cast<size_type>(position - data_);
        emplace_back(std::move(value));
        for (size_type i = size_ - 1; i > index; --i) {
            std::swap(data_[i], data_[i - 1]);
        }
        return data_ + index;
    }

    // Removes one element; returns the element after it.
    iterator erase(const_iterator position) { return erase(position, position + 1); }

    // Removes [first, last); returns the element after the removed range.
    iterator erase(const_iterator first, const_iterator last) {
        const size_type from = static_cast<size_type>(first - data_);
        const size_type to = static_cast<size_type>(last - data_);
        const size_type removed = to - from;
        if (removed == 0) {
            return data_ + from;
        }
        for (size_type i = to; i < size_; ++i) {
            data_[i - removed] = std::move(data_[i]);
        }
        for (size_type i = size_ - removed; i < size_; ++i) {
            data_[i].~T();
        }
        size_ -= removed;
        return data_ + from;
    }

    // Grows with value-initialised elements, or drops elements from the end.
    void resize(size_type n) {
        reserve(n);
        while (size_ < n) {
            new (data_ + size_) T();
            ++size_;
        }
        while (size_ > n) {
            pop_back();
        }
    }

    // Replaces the contents with n copies of value.
    void assign(size_type n, const T& value) {
        clear();
        reserve(n);
        for (size_type i = 0; i < n; ++i) {
            new (data_ + i) T(value);
            ++size_;
        }
    }

    // Destroys every element; the block is kept for reuse.
    void clear() noexcept {
        for (size_type i = 0; i < size_; ++i) {
            data_[i].~T();
        }
        size_ = 0;
    }

    void swap(Array& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    friend bool operator==(const Array& lhs, const Array& rhs) {
        if (lhs.size_ != rhs.size_) {
            return false;
        }
        for (size_type i = 0; i < lhs.size_; ++i) {
            if (!(lhs.data_[i] == rhs.data_[i])) {
                return false;
            }
        }
        return true;
    }
    friend bool operator!=(const Array& lhs, const Array& rhs) { return !(lhs == rhs); }

private:
    void grow() { reserve(capacity_ == 0 ? 4 : capacity_ * 2); }

    void check(size_type index) const {
        if (index >= size_) {
            throw std::out_of_range("Array index out of range");
        }
    }

    // Destroys the elements and gives the block back.
    void release() noexcept {
        clear();
        ::operator delete(data_);
        data_ = nullptr;
        capacity_ = 0;
    }

    T* data_ = nullptr;      // owned block of capacity_ slots
    size_type size_ = 0;     // slots [0, size_) hold live elements
    size_type capacity_ = 0;
};
