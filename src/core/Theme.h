#pragma once

#include "raylib.h"

// The colours of the whole program (T1). There is exactly one Theme in use,
// held as a static member rather than a global variable. Widgets read
// Theme::get() every time they draw and never cache colours, so switching the
// theme changes every screen in the same frame.
class Theme {
public:
    static const Theme& get();
    static bool is_dark();
    static void set_dark(bool dark);
    static void toggle();

    Color background;   // window outside the column
    Color surface;      // the app column and cards
    Color surface_alt;  // chips, input boxes, image placeholders
    Color text;
    Color text_muted;
    Color border;
    Color accent;       // links, primary buttons, unread dots
    Color accent_text;  // text drawn on the accent colour
    Color danger;
    Color like;
    Color success;
    Color warning;
    Color bubble_mine;
    Color bubble_mine_text;
    Color bubble_theirs;
    Color shadow;       // dims the screen behind dialogs

private:
    static Theme light();
    static Theme dark();

    static Theme current_;
    static bool dark_;
};
