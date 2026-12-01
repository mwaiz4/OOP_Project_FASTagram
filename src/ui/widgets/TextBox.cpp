#include "ui/widgets/TextBox.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

#include <algorithm>
#include <cmath>

TextBox* TextBox::focused_ = nullptr;

TextBox::TextBox(const std::string& placeholder, std::size_t max_length)
    : placeholder_(placeholder), max_length_(max_length), password_(false), multiline_(false),
      show_counter_(false), submitted_(false), blink_(0.0f) {}

TextBox::~TextBox() {
    if (focused_ == this) {
        focused_ = nullptr;
    }
}

const std::string& TextBox::text() const { return text_; }

void TextBox::set_text(const std::string& text) {
    text_ = text.size() > max_length_ ? text.substr(0, max_length_) : text;
}

void TextBox::clear() { text_.clear(); }
void TextBox::set_placeholder(const std::string& placeholder) { placeholder_ = placeholder; }
void TextBox::set_password(bool password) { password_ = password; }
void TextBox::set_multiline(bool multiline) { multiline_ = multiline; }
void TextBox::set_show_counter(bool show) { show_counter_ = show; }
void TextBox::set_max_length(std::size_t max_length) { max_length_ = max_length; }
void TextBox::set_on_submit(std::function<void()> on_submit) { on_submit_ = std::move(on_submit); }
bool TextBox::focused() const { return focused_ == this; }
void TextBox::focus() { focused_ = this; }

void TextBox::blur() {
    if (focused_ == this) {
        focused_ = nullptr;
    }
}

bool TextBox::submitted() const { return submitted_; }
int TextBox::hover_cursor() const { return MOUSE_CURSOR_IBEAM; }

void TextBox::insert(const std::string& text) {
    for (char c : text) {
        if (text_.size() >= max_length_) {
            break;
        }
        if (c == '\n' && !multiline_) {
            continue;
        }
        if (c == '\n' || (static_cast<unsigned char>(c) >= 32 && static_cast<unsigned char>(c) < 127)) {
            text_ += c;
        }
    }
}

void TextBox::update(float seconds) {
    Widget::update(seconds);
    submitted_ = false;
    if (!visible_ || !enabled_) {
        blur();
        return;
    }
    if (Input::clicked(bounds_)) {
        focus();
        blink_ = 0.0f;
    } else if (Input::pressed_anywhere() && !hovered_ && focused()) {
        blur();
    }
    if (!focused()) {
        return;
    }
    blink_ += seconds;

    // Characters typed this frame (printable ASCII; the fonts cover it).
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
        if (c >= 32 && c < 127) {
            insert(std::string(1, static_cast<char>(c)));
            blink_ = 0.0f;
        }
    }
    const bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !text_.empty()) {
        if (ctrl) {
            // Ctrl+Backspace removes the last word.
            while (!text_.empty() && text_.back() == ' ') text_.pop_back();
            while (!text_.empty() && text_.back() != ' ') text_.pop_back();
        } else {
            text_.pop_back();
        }
        blink_ = 0.0f;
    }
    if (ctrl && IsKeyPressed(KEY_V)) {
        const char* clipboard = GetClipboardText();
        if (clipboard != nullptr) {
            insert(clipboard);
        }
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        if (multiline_ && IsKeyDown(KEY_LEFT_SHIFT)) {
            insert("\n");
        } else {
            submitted_ = true;
            if (on_submit_) {
                on_submit_();
            }
        }
    }
}

std::string TextBox::shown_text() const {
    return password_ ? std::string(text_.size(), '*') : text_;
}

void TextBox::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    const float radius = multiline_ ? 12.0f : bounds_.height / 2.0f;
    Paint::panel(bounds_, theme.surface_alt, radius);
    Paint::outline(bounds_, focused() ? theme.accent : theme.border, radius, focused() ? 2.0f : 1.0f);

    const float size = 16.0f;
    const float pad = 14.0f;
    const float counter_width = show_counter_ ? 58.0f : 0.0f;
    const float inner_width = bounds_.width - 2.0f * pad - counter_width;

    BeginScissorMode(static_cast<int>(bounds_.x + 4.0f), static_cast<int>(bounds_.y + 2.0f),
                     static_cast<int>(bounds_.width - 8.0f), static_cast<int>(bounds_.height - 4.0f));
    const std::string shown = shown_text();
    float cursor_x = bounds_.x + pad;
    float cursor_y = bounds_.y + (bounds_.height - size) / 2.0f;
    if (shown.empty()) {
        const float y = multiline_ ? bounds_.y + 12.0f : cursor_y;
        Typography::draw(placeholder_, bounds_.x + pad, y, size, theme.text_muted);
        if (multiline_) {
            cursor_y = y;
        }
    } else if (multiline_) {
        const auto lines = Typography::wrap(shown, size, inner_width);
        float y = bounds_.y + 12.0f;
        // Keep the last lines visible when the text is taller than the box.
        const float total = static_cast<float>(lines.size()) * Typography::line_height(size);
        const float overflow = total - (bounds_.height - 24.0f);
        if (overflow > 0.0f) {
            y -= overflow;
        }
        for (const std::string& line : lines) {
            Typography::draw(line, bounds_.x + pad, y, size, theme.text);
            y += Typography::line_height(size);
        }
        cursor_x = bounds_.x + pad + Typography::measure(lines.back(), size);
        cursor_y = y - Typography::line_height(size);
    } else {
        // Single line: scroll so the end of the text stays visible.
        const float width = Typography::measure(shown, size);
        const float shift = std::max(0.0f, width - inner_width);
        Typography::draw(shown, bounds_.x + pad - shift, cursor_y, size, theme.text);
        cursor_x = bounds_.x + pad + width - shift;
    }
    if (focused() && std::fmod(blink_, 1.0f) < 0.55f) {
        DrawRectangleRec(Rectangle{cursor_x + 1.0f, cursor_y, 2.0f, size + 2.0f}, theme.accent);
    }
    EndScissorMode();

    if (show_counter_) {
        const std::string counter = std::to_string(text_.size()) + "/" + std::to_string(max_length_);
        const float width = Typography::measure(counter, 13.0f);
        Typography::draw(counter, bounds_.x + bounds_.width - pad - width,
                         bounds_.y + bounds_.height - 22.0f, 13.0f,
                         text_.size() >= max_length_ ? theme.danger : theme.text_muted);
    }
}
