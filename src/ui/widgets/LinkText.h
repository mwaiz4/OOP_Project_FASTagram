#pragma once

#include "core/TextParser.h"
#include "ui/widgets/Widget.h"

#include <string>
#include "core/Array.h"

// Wrapped rich text (P6, B8): #hashtags, @mentions and web links are
// clickable, and **bold** and *italic* marks are drawn in their faces. It is
// built on the one TextParser, so every caption and comment in the program
// shows links and styles the same way.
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
        bool italic;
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
    Array<Run> runs_;
    bool link_clicked_;
    TextParser::Token clicked_;
    int hovered_run_;
};
