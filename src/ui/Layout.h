#pragma once

#include "raylib.h"

// The frame every screen shares (T2): on wide windows the app stays in a
// centred 480 px column with a top bar and, in the main window, a bottom bar.
class Layout {
public:
    static constexpr float kColumnWidth = 480.0f;
    static constexpr float kTopBar = 56.0f;
    static constexpr float kBottomBar = 60.0f;
    static constexpr float kPad = 16.0f;

    static void update();  // reads the window size once per frame

    static Rectangle window();  // the whole window
    static Rectangle column();
    static Rectangle top_bar();
    static Rectangle bottom_bar();
    static Rectangle content(bool with_bottom_bar);

    static bool overlay();        // F1 layout overlay
    static void toggle_overlay();

private:
    static Rectangle window_;
    static Rectangle column_;
    static bool overlay_;
};
