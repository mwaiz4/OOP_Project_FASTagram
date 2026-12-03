#include "ui/Icons.h"

#include "ui/Typography.h"

#include <cmath>

namespace {

Vector2 at(Vector2 c, float s, float x, float y) {
    return Vector2{c.x + x * s, c.y + y * s};
}

void line(Vector2 c, float s, float x1, float y1, float x2, float y2, float thick, Color color) {
    DrawLineEx(at(c, s, x1, y1), at(c, s, x2, y2), thick, color);
}

void ring(Vector2 center, float radius, float thick, Color color, float start = 0.0f,
          float end = 360.0f) {
    DrawRing(center, radius - thick / 2.0f, radius + thick / 2.0f, start, end, 36, color);
}

void heart(Vector2 c, float s, float thick, Color color, bool filled) {
    const float r = 0.26f * s;
    const Vector2 left = at(c, s, -0.24f, -0.12f);
    const Vector2 right = at(c, s, 0.24f, -0.12f);
    const Vector2 tip = at(c, s, 0.0f, 0.42f);
    if (filled) {
        DrawCircleV(left, r, color);
        DrawCircleV(right, r, color);
        const Vector2 l = at(c, s, -0.49f, -0.03f);
        const Vector2 rr = at(c, s, 0.49f, -0.03f);
        DrawTriangle(l, tip, rr, color);
        DrawTriangle(l, tip, c, color);
        DrawRectangleV(at(c, s, -0.24f, -0.14f), Vector2{0.48f * s, 0.2f * s}, color);
        return;
    }
    ring(left, r, thick, color, 140.0f, 360.0f);
    ring(right, r, thick, color, 180.0f, 400.0f);
    DrawLineEx(at(c, s, -0.44f, 0.05f), tip, thick, color);
    DrawLineEx(at(c, s, 0.44f, 0.05f), tip, thick, color);
}

} // namespace

void Icons::draw(Icon icon, Vector2 c, float size, Color color, bool filled) {
    const float s = size;
    const float t = std::fmax(1.6f, size / 12.0f);  // stroke thickness
    switch (icon) {
    case Icon::Home:
        line(c, s, -0.42f, -0.02f, 0.0f, -0.4f, t, color);
        line(c, s, 0.0f, -0.4f, 0.42f, -0.02f, t, color);
        line(c, s, -0.3f, -0.1f, -0.3f, 0.38f, t, color);
        line(c, s, 0.3f, -0.1f, 0.3f, 0.38f, t, color);
        line(c, s, -0.31f, 0.38f, 0.31f, 0.38f, t, color);
        if (filled) {
            DrawRectangleV(at(c, s, -0.3f, -0.08f), Vector2{0.6f * s, 0.46f * s}, color);
            DrawTriangle(at(c, s, -0.38f, -0.06f), at(c, s, 0.38f, -0.06f), at(c, s, 0.0f, -0.4f), color);
        }
        break;
    case Icon::Search:
        ring(at(c, s, -0.08f, -0.08f), 0.28f * s, t, color);
        line(c, s, 0.13f, 0.13f, 0.4f, 0.4f, t * 1.2f, color);
        break;
    case Icon::Plus:
        DrawRectangleRoundedLinesEx(Rectangle{c.x - 0.4f * s, c.y - 0.4f * s, 0.8f * s, 0.8f * s},
                                    0.35f, 8, t, color);
        line(c, s, 0.0f, -0.2f, 0.0f, 0.2f, t, color);
        line(c, s, -0.2f, 0.0f, 0.2f, 0.0f, t, color);
        break;
    case Icon::Bell:
        ring(at(c, s, 0.0f, -0.05f), 0.27f * s, t, color, 180.0f, 360.0f);
        line(c, s, -0.27f, -0.05f, -0.3f, 0.25f, t, color);
        line(c, s, 0.27f, -0.05f, 0.3f, 0.25f, t, color);
        line(c, s, -0.4f, 0.27f, 0.4f, 0.27f, t, color);
        DrawCircleV(at(c, s, 0.0f, 0.38f), 0.07f * s, color);
        if (filled) {
            DrawCircleSector(at(c, s, 0.0f, -0.05f), 0.27f * s, 180.0f, 360.0f, 18, color);
            DrawRectangleV(at(c, s, -0.28f, -0.05f), Vector2{0.56f * s, 0.32f * s}, color);
        }
        break;
    case Icon::User:
        if (filled) {
            DrawCircleV(at(c, s, 0.0f, -0.16f), 0.18f * s, color);
            DrawCircleSector(at(c, s, 0.0f, 0.42f), 0.36f * s, 180.0f, 360.0f, 18, color);
        } else {
            ring(at(c, s, 0.0f, -0.16f), 0.18f * s, t, color);
            ring(at(c, s, 0.0f, 0.42f), 0.34f * s, t, color, 180.0f, 360.0f);
        }
        break;
    case Icon::Heart:
        heart(c, s, t, color, filled);
        break;
    case Icon::Comment:
        // A round speech bubble with a tail at the lower left.
        ring(at(c, s, 0.02f, -0.04f), 0.36f * s, t, color, 0.0f, 112.0f);
        ring(at(c, s, 0.02f, -0.04f), 0.36f * s, t, color, 150.0f, 360.0f);
        line(c, s, -0.22f, 0.24f, -0.4f, 0.4f, t, color);
        line(c, s, -0.4f, 0.4f, -0.1f, 0.32f, t, color);
        break;
    case Icon::Send:
        line(c, s, -0.4f, -0.05f, 0.4f, -0.38f, t, color);
        line(c, s, 0.4f, -0.38f, 0.08f, 0.4f, t, color);
        line(c, s, 0.08f, 0.4f, -0.04f, 0.02f, t, color);
        line(c, s, -0.04f, 0.02f, -0.4f, -0.05f, t, color);
        line(c, s, -0.04f, 0.02f, 0.4f, -0.38f, t, color);
        break;
    case Icon::Bookmark:
        line(c, s, -0.26f, -0.4f, 0.26f, -0.4f, t, color);
        line(c, s, -0.26f, -0.4f, -0.26f, 0.4f, t, color);
        line(c, s, 0.26f, -0.4f, 0.26f, 0.4f, t, color);
        line(c, s, -0.26f, 0.4f, 0.0f, 0.18f, t, color);
        line(c, s, 0.26f, 0.4f, 0.0f, 0.18f, t, color);
        break;
    case Icon::Back:
    case Icon::ChevronLeft:
        line(c, s, 0.14f, -0.32f, -0.16f, 0.0f, t * 1.15f, color);
        line(c, s, -0.16f, 0.0f, 0.14f, 0.32f, t * 1.15f, color);
        break;
    case Icon::ChevronRight:
        line(c, s, -0.14f, -0.32f, 0.16f, 0.0f, t * 1.15f, color);
        line(c, s, 0.16f, 0.0f, -0.14f, 0.32f, t * 1.15f, color);
        break;
    case Icon::Close:
        line(c, s, -0.28f, -0.28f, 0.28f, 0.28f, t, color);
        line(c, s, 0.28f, -0.28f, -0.28f, 0.28f, t, color);
        break;
    case Icon::Gear:
        ring(c, 0.27f * s, t * 1.3f, color);
        ring(c, 0.1f * s, t, color);
        for (int i = 0; i < 8; ++i) {
            const float angle = static_cast<float>(i) * 0.785398f;
            const float cs = std::cos(angle);
            const float sn = std::sin(angle);
            DrawLineEx(Vector2{c.x + cs * 0.3f * s, c.y + sn * 0.3f * s},
                       Vector2{c.x + cs * 0.44f * s, c.y + sn * 0.44f * s}, t * 1.6f, color);
        }
        break;
    case Icon::Dots:
        for (int i = -1; i <= 1; ++i) {
            DrawCircleV(at(c, s, 0.3f * static_cast<float>(i), 0.0f), 0.07f * s, color);
        }
        break;
    case Icon::Check:
        line(c, s, -0.32f, 0.02f, -0.08f, 0.26f, t * 1.2f, color);
        line(c, s, -0.08f, 0.26f, 0.34f, -0.24f, t * 1.2f, color);
        break;
    case Icon::Pin:
        ring(at(c, s, 0.0f, -0.12f), 0.2f * s, t, color);
        line(c, s, 0.0f, 0.08f, 0.0f, 0.42f, t, color);
        break;
    case Icon::Calendar:
        DrawRectangleRoundedLinesEx(Rectangle{c.x - 0.38f * s, c.y - 0.3f * s, 0.76f * s, 0.68f * s},
                                    0.2f, 6, t, color);
        line(c, s, -0.38f, -0.08f, 0.38f, -0.08f, t, color);
        line(c, s, -0.18f, -0.42f, -0.18f, -0.22f, t, color);
        line(c, s, 0.18f, -0.42f, 0.18f, -0.22f, t, color);
        break;
    case Icon::Megaphone:
        line(c, s, -0.36f, -0.12f, -0.36f, 0.12f, t, color);
        line(c, s, -0.36f, -0.12f, 0.3f, -0.36f, t, color);
        line(c, s, -0.36f, 0.12f, 0.3f, 0.36f, t, color);
        line(c, s, 0.3f, -0.36f, 0.3f, 0.36f, t, color);
        line(c, s, -0.22f, 0.15f, -0.14f, 0.42f, t, color);
        break;
    case Icon::Users:
        ring(at(c, s, -0.16f, -0.14f), 0.15f * s, t, color);
        ring(at(c, s, -0.16f, 0.38f), 0.28f * s, t, color, 180.0f, 360.0f);
        ring(at(c, s, 0.2f, -0.2f), 0.13f * s, t, color);
        ring(at(c, s, 0.24f, 0.3f), 0.24f * s, t, color, 200.0f, 360.0f);
        break;
    case Icon::Photo:
        DrawRectangleRoundedLinesEx(Rectangle{c.x - 0.4f * s, c.y - 0.32f * s, 0.8f * s, 0.64f * s},
                                    0.15f, 6, t, color);
        line(c, s, -0.3f, 0.2f, -0.06f, -0.04f, t, color);
        line(c, s, -0.06f, -0.04f, 0.1f, 0.12f, t, color);
        line(c, s, 0.1f, 0.12f, 0.3f, 0.2f, t, color);
        DrawCircleV(at(c, s, 0.18f, -0.14f), 0.06f * s, color);
        break;
    case Icon::Lock:
        DrawRectangleRounded(Rectangle{c.x - 0.3f * s, c.y - 0.04f * s, 0.6f * s, 0.44f * s}, 0.2f, 6, color);
        ring(at(c, s, 0.0f, -0.08f), 0.2f * s, t, color, 180.0f, 360.0f);
        line(c, s, -0.2f, -0.08f, -0.2f, 0.0f, t, color);
        line(c, s, 0.2f, -0.08f, 0.2f, 0.0f, t, color);
        break;
    case Icon::Play:
        DrawTriangle(at(c, s, -0.26f, -0.38f), at(c, s, -0.26f, 0.38f), at(c, s, 0.38f, 0.0f), color);
        break;
    case Icon::Pause:
        DrawRectangleV(at(c, s, -0.3f, -0.36f), Vector2{0.2f * s, 0.72f * s}, color);
        DrawRectangleV(at(c, s, 0.1f, -0.36f), Vector2{0.2f * s, 0.72f * s}, color);
        break;
    case Icon::Shutter:
        DrawRectangleRoundedLinesEx(Rectangle{c.x - 0.42f * s, c.y - 0.24f * s, 0.84f * s, 0.6f * s}, 0.2f, 6, t,
                                    color);
        line(c, s, -0.16f, -0.24f, -0.1f, -0.36f, t, color);
        line(c, s, -0.1f, -0.36f, 0.1f, -0.36f, t, color);
        line(c, s, 0.1f, -0.36f, 0.16f, -0.24f, t, color);
        ring(at(c, s, 0.0f, 0.06f), 0.16f * s, t, color);
        if (filled) {
            DrawCircleV(at(c, s, 0.0f, 0.06f), 0.1f * s, color);
        }
        break;
    case Icon::Video:
        DrawRectangleRoundedLinesEx(Rectangle{c.x - 0.42f * s, c.y - 0.26f * s, 0.6f * s, 0.52f * s}, 0.2f, 6, t,
                                    color);
        DrawTriangle(at(c, s, 0.2f, 0.0f), at(c, s, 0.44f, 0.2f), at(c, s, 0.44f, -0.2f), color);
        break;
    case Icon::Speaker:
    case Icon::SpeakerOff:
        DrawRectangleV(at(c, s, -0.4f, -0.12f), Vector2{0.16f * s, 0.24f * s}, color);
        DrawTriangle(at(c, s, -0.26f, -0.12f), at(c, s, -0.26f, 0.12f), at(c, s, 0.02f, 0.34f), color);
        DrawTriangle(at(c, s, -0.26f, -0.12f), at(c, s, 0.02f, 0.34f), at(c, s, 0.02f, -0.34f), color);
        if (icon == Icon::Speaker) {
            ring(at(c, s, 0.02f, 0.0f), 0.18f * s, t, color, -50.0f, 50.0f);
            ring(at(c, s, 0.02f, 0.0f), 0.34f * s, t, color, -50.0f, 50.0f);
        } else {
            line(c, s, 0.14f, -0.14f, 0.42f, 0.14f, t, color);
            line(c, s, 0.14f, 0.14f, 0.42f, -0.14f, t, color);
        }
        break;
    case Icon::Trash:
        line(c, s, -0.36f, -0.26f, 0.36f, -0.26f, t, color);
        line(c, s, -0.12f, -0.38f, 0.12f, -0.38f, t, color);
        line(c, s, -0.26f, -0.26f, -0.2f, 0.4f, t, color);
        line(c, s, 0.26f, -0.26f, 0.2f, 0.4f, t, color);
        line(c, s, -0.2f, 0.4f, 0.2f, 0.4f, t, color);
        break;
    case Icon::Edit:
        line(c, s, -0.3f, 0.3f, 0.24f, -0.24f, t * 1.4f, color);
        line(c, s, -0.36f, 0.38f, -0.3f, 0.2f, t, color);
        line(c, s, -0.36f, 0.38f, -0.18f, 0.32f, t, color);
        break;
    case Icon::Moon:
        DrawCircleV(c, 0.34f * s, color);
        break;
    }
}

void Icons::draw_logo(Vector2 center, float size, Color ring_color, Color letter) {
    const float radius = size / 2.0f;
    DrawRing(center, radius * 0.78f, radius, 0.0f, 360.0f, 48, ring_color);
    DrawCircleV(Vector2{center.x + radius * 0.62f, center.y - radius * 0.62f}, radius * 0.14f, ring_color);
    const float letter_size = size * 0.62f;
    Typography::draw_centered("F", Rectangle{center.x - radius, center.y - radius, size, size},
                              letter_size, letter, true);
}
