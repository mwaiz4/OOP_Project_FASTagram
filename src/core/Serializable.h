#pragma once

#include <iosfwd>

// The one interface every saved model class fulfils (section 5, D1).
// A manager writes the record's type tag first; the object writes the rest.
class Serializable {
public:
    virtual ~Serializable() = default;

    virtual void write(std::ostream& out) const = 0;
    virtual void read(std::istream& in) = 0;
};
