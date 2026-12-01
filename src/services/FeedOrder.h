#pragma once

#include <string>

class Account;
class Post;

// How the home feed is ordered (F4). An order is a small swappable callable
// object: the feed holds whichever order it was given and calls it, so a new
// order never changes the feed itself.
class FeedOrder {
public:
    virtual ~FeedOrder() = default;

    // true when a should appear above b.
    virtual bool operator()(const Post* a, const Post* b) const = 0;
    // Lets an order leave posts out; the default keeps everything.
    virtual bool keep(const Post&, const Account&) const { return true; }
    virtual std::string name() const = 0;
};
