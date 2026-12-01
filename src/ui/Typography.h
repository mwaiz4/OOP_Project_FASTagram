#pragma once

#include "raylib.h"

#include <string>
#include <vector>

// Text drawing for the whole program. Uses resources/fonts/ui.ttf and
// ui_bold.ttf when the team adds them, otherwise the system's Segoe UI when it
// is installed (loaded at run time, never copied), otherwise raylib's default.
class Typography {
public:
    static void load();    // after the window exists
    static void unload();

    static void draw(const std::string& text, float x, float y, float size, Color color,
                     bool bold = false);
    static void draw_centered(const std::string& text, Rectangle area, float size, Color color,
                              bool bold = false);
    static float measure(const std::string& text, float size, bool bold = false);
    static float line_height(float size);

    // Word wrap; very long words are split.
    static std::vector<std::string> wrap(const std::string& text, float size, float width,
                                         bool bold = false);
    // Draws wrapped text and returns the height it used.
    static float draw_wrapped(const std::string& text, float x, float y, float width, float size,
                              Color color, bool bold = false);
    static float wrapped_height(const std::string& text, float width, float size, bool bold = false);
    static std::string ellipsize(const std::string& text, float size, float width, bool bold = false);

private:
    static const Font& font(bool bold);
    static float spacing(float size, bool bold);

    static Font regular_;
    static Font bold_;
    static bool regular_loaded_;
    static bool bold_loaded_;
};
