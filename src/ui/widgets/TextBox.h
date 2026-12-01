#pragma once

#include "ui/widgets/Widget.h"

#include <cstddef>
#include <functional>
#include <string>

// A single text field. Only one text box has the keyboard focus at a time;
// that box is remembered in a static member. Multi-line boxes wrap their
// text and grow nothing: the screen gives them their height.
class TextBox : public Widget {
public:
    explicit TextBox(const std::string& placeholder = "", std::size_t max_length = 200);
    ~TextBox() override;

    TextBox(const TextBox&) = delete;
    TextBox& operator=(const TextBox&) = delete;

    const std::string& text() const;
    void set_text(const std::string& text);
    void clear();
    void set_placeholder(const std::string& placeholder);
    void set_password(bool password);
    void set_multiline(bool multiline);
    void set_show_counter(bool show);
    void set_max_length(std::size_t max_length);
    void set_on_submit(std::function<void()> on_submit);

    bool focused() const;
    void focus();
    void blur();
    bool submitted() const;  // Enter was pressed this frame

    void update(float seconds) override;
    void draw() const override;

protected:
    int hover_cursor() const override;

private:
    void insert(const std::string& text);
    std::string shown_text() const;

    std::string text_;
    std::string placeholder_;
    std::size_t max_length_;
    bool password_;
    bool multiline_;
    bool show_counter_;
    bool submitted_;
    float blink_;
    std::function<void()> on_submit_;

    static TextBox* focused_;
};
