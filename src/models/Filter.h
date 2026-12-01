#pragma once

#include <string>

class Picture;

// A picture filter (C4). Every filter is a small callable object (a functor)
// answering the same call, filter(picture), so the editor does not care which
// one it holds.
class Filter {
public:
    explicit Filter(float strength);
    virtual ~Filter();

    virtual void operator()(Picture& picture) const = 0;
    virtual Filter* clone() const = 0;  // caller owns the copy
    virtual std::string name() const = 0;

    float strength() const;
    // Returns *this, so calls can be chained: f.set_strength(0.5f)(picture).
    Filter& set_strength(float strength);

protected:
    static unsigned char to_byte(float value);

private:
    float strength_;  // -1 .. 1
};
