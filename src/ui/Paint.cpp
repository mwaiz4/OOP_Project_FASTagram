#include "ui/Paint.h"

#include "core/Theme.h"
#include "services/ImageStore.h"
#include "ui/Typography.h"

#include <algorithm>

float Paint::roundness(Rectangle area, float radius) {
    const float shorter = std::min(area.width, area.height);
    return shorter <= 0.0f ? 0.0f : std::min(1.0f, 2.0f * radius / shorter);
}

void Paint::panel(Rectangle area, Color color, float radius) {
    if (radius <= 0.0f) {
        DrawRectangleRec(area, color);
    } else {
        DrawRectangleRounded(area, roundness(area, radius), 8, color);
    }
}

void Paint::outline(Rectangle area, Color color, float radius, float thick) {
    DrawRectangleRoundedLinesEx(area, roundness(area, radius), 8, thick, color);
}

void Paint::divider(float x1, float x2, float y) {
    DrawLineEx(Vector2{x1, y}, Vector2{x2, y}, 1.0f, Theme::get().border);
}

Color Paint::blend(Color a, Color b, float amount) {
    return ColorLerp(a, b, std::min(1.0f, std::max(0.0f, amount)));
}

Color Paint::tint_for(int seed) {
    static const Color colors[] = {
        Color{94, 129, 244, 255}, Color{236, 112, 99, 255}, Color{88, 186, 140, 255},
        Color{244, 170, 66, 255}, Color{170, 110, 220, 255}, Color{70, 170, 200, 255},
        Color{220, 100, 160, 255}, Color{120, 140, 100, 255},
    };
    const unsigned index = static_cast<unsigned>(seed < 0 ? -seed : seed) % 8u;
    return colors[index];
}

float Paint::pill(const std::string& text, float x, float y, float size, Color background,
                  Color foreground) {
    const float width = Typography::measure(text, size, true) + size * 1.2f;
    const Rectangle area{x, y, width, size + 8.0f};
    panel(area, background, area.height / 2.0f);
    Typography::draw_centered(text, area, size, foreground, true);
    return width;
}

void Paint::badge_count(Vector2 center, int count) {
    if (count <= 0) {
        return;
    }
    const std::string text = count > 99 ? "99+" : std::to_string(count);
    const float width = std::max(18.0f, Typography::measure(text, 12.0f, true) + 10.0f);
    const Rectangle area{center.x - width / 2.0f, center.y - 9.0f, width, 18.0f};
    panel(area, Theme::get().like, 9.0f);
    Typography::draw_centered(text, area, 12.0f, WHITE, true);
}

void Paint::placeholder(Rectangle area) {
    const Theme& theme = Theme::get();
    DrawRectangleRec(area, theme.surface_alt);
    DrawLineEx(Vector2{area.x, area.y}, Vector2{area.x + area.width, area.y + area.height}, 1.0f, theme.border);
    DrawLineEx(Vector2{area.x + area.width, area.y}, Vector2{area.x, area.y + area.height}, 1.0f, theme.border);
}

void Paint::picture(ImageStore& images, const std::string& name, Rectangle area, float) {
    const Texture2D* texture = images.texture(name);
    if (texture == nullptr || area.width <= 0.0f || area.height <= 0.0f) {
        placeholder(area);
        return;
    }
    const float tw = static_cast<float>(texture->width);
    const float th = static_cast<float>(texture->height);
    const float scale = std::max(area.width / tw, area.height / th);
    const float sw = area.width / scale;
    const float sh = area.height / scale;
    const Rectangle source{(tw - sw) / 2.0f, (th - sh) / 2.0f, sw, sh};
    DrawTexturePro(*texture, source, area, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}
