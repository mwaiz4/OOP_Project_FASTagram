#include "ui/Typography.h"

#include <cmath>
#include "core/Array.h"

Font Typography::regular_{};
Font Typography::bold_{};
Font Typography::italic_{};
Font Typography::bold_italic_{};
bool Typography::regular_loaded_ = false;
bool Typography::bold_loaded_ = false;
bool Typography::italic_loaded_ = false;
bool Typography::bold_italic_loaded_ = false;

namespace {

bool try_load(const char* path, Font& font) {
    if (!FileExists(path)) {
        return false;
    }
    // Printable ASCII plus the few typographic marks the interface uses.
    Array<int> codepoints;
    for (int c = 32; c < 127; ++c) {
        codepoints.push_back(c);
    }
    for (int c : {0x00B7, 0x2026, 0x2014, 0x2019, 0x00E9, 0x00A9}) {  // · … — ’ é ©
        codepoints.push_back(c);
    }
    font = LoadFontEx(path, 64, codepoints.data(), static_cast<int>(codepoints.size()));
    if (font.texture.id == 0) {
        return false;
    }
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    return true;
}

} // namespace

void Typography::load() {
    regular_loaded_ = try_load("resources/fonts/ui.ttf", regular_) ||
                      try_load("C:/Windows/Fonts/segoeui.ttf", regular_) ||
                      try_load("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", regular_);
    bold_loaded_ = try_load("resources/fonts/ui_bold.ttf", bold_) ||
                   try_load("C:/Windows/Fonts/seguisb.ttf", bold_) ||
                   try_load("C:/Windows/Fonts/segoeuib.ttf", bold_) ||
                   try_load("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", bold_);
    italic_loaded_ = try_load("resources/fonts/ui_italic.ttf", italic_) ||
                     try_load("C:/Windows/Fonts/segoeuii.ttf", italic_) ||
                     try_load("/usr/share/fonts/truetype/dejavu/DejaVuSans-Oblique.ttf", italic_);
    bold_italic_loaded_ = try_load("resources/fonts/ui_bold_italic.ttf", bold_italic_) ||
                          try_load("C:/Windows/Fonts/seguisbi.ttf", bold_italic_) ||
                          try_load("C:/Windows/Fonts/segoeuiz.ttf", bold_italic_) ||
                          try_load("/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf", bold_italic_);
}

void Typography::unload() {
    if (regular_loaded_) {
        UnloadFont(regular_);
        regular_loaded_ = false;
    }
    if (bold_loaded_) {
        UnloadFont(bold_);
        bold_loaded_ = false;
    }
    if (italic_loaded_) {
        UnloadFont(italic_);
        italic_loaded_ = false;
    }
    if (bold_italic_loaded_) {
        UnloadFont(bold_italic_);
        bold_italic_loaded_ = false;
    }
}

const Font& Typography::font(bool bold, bool italic) {
    if (italic && bold && bold_italic_loaded_) {
        return bold_italic_;
    }
    if (italic && !bold && italic_loaded_) {
        return italic_;
    }
    if (bold && bold_loaded_) {
        return bold_;
    }
    if (regular_loaded_) {
        return regular_;
    }
    static Font fallback{};
    fallback = GetFontDefault();
    return fallback;
}

float Typography::spacing(float size, bool bold) {
    const bool custom = bold ? (bold_loaded_ || regular_loaded_) : regular_loaded_;
    return custom ? 0.0f : size / 10.0f;
}

void Typography::draw(const std::string& text, float x, float y, float size, Color color, bool bold,
                      bool italic) {
    const Font& f = font(bold, italic);
    DrawTextEx(f, text.c_str(), Vector2{std::round(x), std::round(y)}, size, spacing(size, bold), color);
    // Without a bold font, fake it with a second pass one pixel to the right.
    if (bold && !bold_loaded_ && !(italic && bold_italic_loaded_)) {
        DrawTextEx(f, text.c_str(), Vector2{std::round(x) + 1.0f, std::round(y)}, size,
                   spacing(size, bold), color);
    }
}

void Typography::draw_centered(const std::string& text, Rectangle area, float size, Color color,
                               bool bold) {
    const float width = measure(text, size, bold);
    draw(text, area.x + (area.width - width) / 2.0f, area.y + (area.height - size) / 2.0f, size,
         color, bold);
}

float Typography::measure(const std::string& text, float size, bool bold, bool italic) {
    return MeasureTextEx(font(bold, italic), text.c_str(), size, spacing(size, bold)).x;
}

float Typography::line_height(float size) {
    return std::round(size * 1.3f);
}

Array<std::string> Typography::wrap(const std::string& text, float size, float width, bool bold) {
    Array<std::string> lines;
    std::string paragraph;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t newline = text.find('\n', start);
        paragraph = text.substr(start, newline == std::string::npos ? std::string::npos : newline - start);

        std::string line;
        std::size_t i = 0;
        while (i < paragraph.size()) {
            std::size_t end = paragraph.find(' ', i);
            std::string word = paragraph.substr(i, end == std::string::npos ? std::string::npos : end - i);
            i = end == std::string::npos ? paragraph.size() : end + 1;

            const std::string candidate = line.empty() ? word : line + " " + word;
            if (measure(candidate, size, bold) <= width) {
                line = candidate;
                continue;
            }
            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }
            // Split a word that is wider than the whole line.
            while (measure(word, size, bold) > width && word.size() > 1) {
                std::size_t cut = word.size() - 1;
                while (cut > 1 && measure(word.substr(0, cut), size, bold) > width) {
                    --cut;
                }
                lines.push_back(word.substr(0, cut));
                word = word.substr(cut);
            }
            line = word;
        }
        lines.push_back(line);
        if (newline == std::string::npos) {
            break;
        }
        start = newline + 1;
    }
    return lines;
}

float Typography::draw_wrapped(const std::string& text, float x, float y, float width, float size,
                               Color color, bool bold) {
    float offset = 0.0f;
    for (const std::string& line : wrap(text, size, width, bold)) {
        draw(line, x, y + offset, size, color, bold);
        offset += line_height(size);
    }
    return offset;
}

float Typography::wrapped_height(const std::string& text, float width, float size, bool bold) {
    return static_cast<float>(wrap(text, size, width, bold).size()) * line_height(size);
}

std::string Typography::ellipsize(const std::string& text, float size, float width, bool bold) {
    if (measure(text, size, bold) <= width) {
        return text;
    }
    std::string cut = text;
    while (!cut.empty() && measure(cut + "...", size, bold) > width) {
        cut.pop_back();
    }
    return cut + "...";
}
