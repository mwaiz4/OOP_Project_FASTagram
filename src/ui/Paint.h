#pragma once

#include "raylib.h"

#include <string>

class ImageStore;

// Small drawing helpers shared by every widget and screen, so panels,
// pictures and labels look the same everywhere.
class Paint {
public:
    static float roundness(Rectangle area, float radius);
    static void panel(Rectangle area, Color color, float radius = 12.0f);
    static void outline(Rectangle area, Color color, float radius = 12.0f, float thick = 1.0f);
    static void divider(float x1, float x2, float y);
    static Color blend(Color a, Color b, float amount);  // 0 = a, 1 = b
    static Color tint_for(int seed);                     // a stable colour per Id

    // A pill with text; returns its width.
    static float pill(const std::string& text, float x, float y, float size, Color background,
                      Color foreground);
    static void badge_count(Vector2 center, int count);

    // Draws a picture from the store, cropped to fill the area ("cover").
    // Missing pictures draw a grey placeholder with a cross.
    static void picture(ImageStore& images, const std::string& name, Rectangle area,
                        float radius = 0.0f);
    static void placeholder(Rectangle area);
};
