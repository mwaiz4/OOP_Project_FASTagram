#pragma once

#include "raylib.h"

#include <string>
#include <vector>

// One view of the mouse for the whole frame. A click is handed to the first
// control that asks for it and then consumed, so a click on the bottom bar
// never also reaches the screen under it. Clip rectangles stop scrolled-away
// content from reacting, and blocking stops everything under an open dialog.
// All state is held in static members: there is one mouse.
class Input {
public:
    static void begin_frame(float seconds);
    static void end_frame();  // applies the cursor shape the controls asked for

    static Vector2 mouse();
    static bool hover(Rectangle area);
    static bool clicked(Rectangle area);         // left press inside; consumes it
    static bool double_clicked(Rectangle area);  // second press within 0.35 s; consumes it
    static bool right_clicked(Rectangle area);
    static bool pressed_anywhere();              // raw left press this frame
    static bool mouse_down();
    static void consume_click();

    static float wheel();
    static void consume_wheel();

    static void push_clip(Rectangle area);
    static void pop_clip();
    static void set_blocked(bool blocked);
    static bool blocked();

    static void request_cursor(int cursor);
    static void show_tooltip(const std::string& text, Vector2 at);
    static const std::string& tooltip();
    static Vector2 tooltip_position();

    // Bounds of every widget updated this frame, for the F1 layout overlay.
    static void note_widget(Rectangle bounds);
    static const std::vector<Rectangle>& widget_bounds();

private:
    static bool inside_clip(Vector2 point);

    static Vector2 mouse_;
    static bool press_;
    static bool press_consumed_;
    static bool double_press_;
    static bool right_press_;
    static float wheel_;
    static bool blocked_;
    static int cursor_;
    static double last_press_time_;
    static Vector2 last_press_pos_;
    static std::vector<Rectangle> clips_;
    static std::string tooltip_;
    static Vector2 tooltip_pos_;
    static std::vector<Rectangle> widget_bounds_;
};
