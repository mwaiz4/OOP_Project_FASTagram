#pragma once

#include "raylib.h"

#include <string>

class ScreenManager;
struct AppContext;

// The base of every screen (F3). Every screen inherits the same frame: the
// ScreenManager draws the top bar (title or app mark, back arrow) and the
// bottom bar around it, and Esc goes back through the same code for all.
// Screens are deleted through this base, so the destructor is virtual.
class Screen {
public:
    Screen(AppContext& ctx, ScreenManager& screens);
    virtual ~Screen();

    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;

    virtual std::string title() const;       // empty = the app mark
    virtual bool shows_bottom_bar() const;
    // True for screens that lay out the whole window themselves (login and
    // sign-up): no top bar, no column; content() is the whole window.
    virtual bool full_window() const;
    virtual void on_show();                  // became the visible screen
    virtual void on_hide();                  // another screen is now showing

    virtual void update(float seconds) = 0;
    virtual void draw() const = 0;

    // Optional actions on the right of the top bar.
    virtual void update_top_bar(Rectangle bar, float seconds);
    virtual void draw_top_bar(Rectangle bar) const;

protected:
    Rectangle content() const;  // the area between the bars

    AppContext& ctx_;
    ScreenManager& screens_;
};
