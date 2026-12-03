#include "ui/widgets/LinkText.h"

#include "core/Theme.h"
#include "ui/Input.h"
#include "ui/Typography.h"

LinkText::LinkText()
    : font_size_(16.0f), width_(0.0f), bold_first_(false), height_(0.0f), custom_color_(false),
      color_(BLACK), link_clicked_(false), clicked_{TextParser::Token::Kind::Text, "", ""},
      hovered_run_(-1) {}

void LinkText::set(const std::string& text, float font_size, float width, bool bold_first_word) {
    if (text == text_ && font_size == font_size_ && width == width_ && bold_first_word == bold_first_) {
        return;
    }
    text_ = text;
    font_size_ = font_size;
    width_ = width;
    bold_first_ = bold_first_word;
    layout();
}

float LinkText::height() const { return height_; }

void LinkText::set_position(float x, float y) {
    bounds_ = Rectangle{x, y, width_, height_};
}

void LinkText::set_color(Color color) {
    color_ = color;
    custom_color_ = true;
}

void LinkText::use_theme_color() { custom_color_ = false; }
bool LinkText::link_clicked() const { return link_clicked_; }
const TextParser::Token& LinkText::clicked_link() const { return clicked_; }
int LinkText::hover_cursor() const { return hovered_run_ >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT; }

void LinkText::layout() {
    runs_.clear();
    const float space = Typography::measure(" ", font_size_);
    const float line = Typography::line_height(font_size_);
    float x = 0.0f;
    float y = 0.0f;
    bool first_word = true;

    for (const TextParser::Token& token : TextParser::tokenize(text_)) {
        // Split each token into words so wrapping happens between words.
        std::size_t i = 0;
        const std::string& text = token.text;
        while (i < text.size()) {
            if (text[i] == '\n') {
                x = 0.0f;
                y += line;
                ++i;
                continue;
            }
            if (text[i] == ' ') {
                x += space;
                ++i;
                continue;
            }
            std::size_t end = i;
            while (end < text.size() && text[end] != ' ' && text[end] != '\n') {
                ++end;
            }
            std::string word = text.substr(i, end - i);
            i = end;
            const bool bold = (bold_first_ && first_word) || token.bold;
            const bool italic = token.italic;
            first_word = false;
            float word_width = Typography::measure(word, font_size_, bold, italic);
            if (x > 0.0f && x + word_width > width_) {
                x = 0.0f;
                y += line;
            }
            // A single word wider than the line is cut into pieces.
            while (word_width > width_ && word.size() > 1) {
                std::size_t cut = word.size() - 1;
                while (cut > 1 && Typography::measure(word.substr(0, cut), font_size_, bold, italic) > width_) {
                    --cut;
                }
                runs_.push_back(Run{word.substr(0, cut), token, x, y,
                                    Typography::measure(word.substr(0, cut), font_size_, bold, italic), bold, italic});
                word = word.substr(cut);
                word_width = Typography::measure(word, font_size_, bold, italic);
                x = 0.0f;
                y += line;
            }
            runs_.push_back(Run{word, token, x, y, word_width, bold, italic});
            x += word_width;
        }
    }
    height_ = text_.empty() ? 0.0f : y + line;
    bounds_.width = width_;
    bounds_.height = height_;
}

Rectangle LinkText::run_rect(const Run& run) const {
    return Rectangle{bounds_.x + run.x, bounds_.y + run.y, run.width, Typography::line_height(font_size_)};
}

void LinkText::update(float seconds) {
    link_clicked_ = false;
    hovered_run_ = -1;
    if (!visible_) {
        return;
    }
    for (std::size_t i = 0; i < runs_.size(); ++i) {
        const Run& run = runs_[i];
        if (run.token.kind != TextParser::Token::Kind::Text && Input::hover(run_rect(run))) {
            hovered_run_ = static_cast<int>(i);
            if (Input::clicked(run_rect(run))) {
                link_clicked_ = true;
                clicked_ = run.token;
            }
        }
    }
    if (hovered_run_ >= 0) {
        Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        const Run& run = runs_[static_cast<std::size_t>(hovered_run_)];
        if (run.token.kind == TextParser::Token::Kind::Link) {
            Input::show_tooltip(run.token.value, Input::mouse());
        }
    }
    (void)seconds;
}

void LinkText::draw() const {
    if (!visible_) {
        return;
    }
    const Theme& theme = Theme::get();
    const Color base = custom_color_ ? color_ : theme.text;
    for (std::size_t i = 0; i < runs_.size(); ++i) {
        const Run& run = runs_[i];
        const bool link = run.token.kind != TextParser::Token::Kind::Text;
        const Color color = link ? theme.accent : base;
        Typography::draw(run.text, bounds_.x + run.x, bounds_.y + run.y, font_size_, color, run.bold, run.italic);
        // Web links are underlined; tags and names only while hovered.
        const bool web = run.token.kind == TextParser::Token::Kind::Link;
        if (link && (web || static_cast<int>(i) == hovered_run_)) {
            const Rectangle r = run_rect(run);
            DrawLineEx(Vector2{r.x, r.y + font_size_ + 2.0f}, Vector2{r.x + r.width, r.y + font_size_ + 2.0f},
                       1.0f, theme.accent);
        }
    }
}
