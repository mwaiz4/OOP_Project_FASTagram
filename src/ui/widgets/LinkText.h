#pragma once

#include "core/TextParser.h"
#include "ui/widgets/Widget.h"

#include <string>
#include <vector>

// Wrapped text whose #hashtags and @mentions are links (P6). It is built on
// the one TextParser, so every caption and comment in the program shows
// links the same way.
class LinkText : public Widget {
public:
    LinkText();

    // Lays the text out for a width. Cheap to call again with the same values.
    void set(const std::string& text, float font_size, float width, bool bold_first_word = false);
    float height() const;
    void set_position(float x, float y);
    void set_color(Color color);
    void use_theme_color();

    // The link clicked this frame, if any.
    bool link_clicked() const;
    const TextParser::Token& clicked_link() const;

    void update(float seconds) override;
    void draw() const override;

protected:
    int hover_cursor() const override;

private:
    struct Run {
        std::string text;
        TextParser::Token token;
        float x;
        float y;
        float width;
        bool bold;
    };

    void layout();
    Rectangle run_rect(const Run& run) const;

    std::string text_;
    float font_size_;
    float width_;
    bool bold_first_;
    float height_;
    bool custom_color_;
    Color color_;
    std::vector<Run> runs_;
    bool link_clicked_;
    TextParser::Token clicked_;
    int hovered_run_;
};
