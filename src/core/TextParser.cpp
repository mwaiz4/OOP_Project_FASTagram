#include "core/TextParser.h"

#include <algorithm>
#include <cctype>

namespace {

bool is_name_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '.';
}

bool starts_with(const std::string& text, std::size_t at, const char* prefix) {
    return text.compare(at, std::char_traits<char>::length(prefix), prefix) == 0;
}

// Characters a bare web link may contain.
bool is_url_char(char c) {
    return c > ' ' && c != '<' && c != '>' && c != '"' && c != ')' && c != ']';
}

Array<std::string> collect(const std::string& text, TextParser::Token::Kind kind) {
    Array<std::string> result;
    for (const TextParser::Token& token : TextParser::tokenize(text)) {
        if (token.kind == kind &&
            std::find(result.begin(), result.end(), token.value) == result.end()) {
            result.push_back(token.value);
        }
    }
    return result;
}

// Builds the token list: plain characters collect into one Text token until
// a link starts or the style changes.
class Builder {
public:
    explicit Builder(Array<TextParser::Token>& tokens) : tokens_(tokens) {}

    void add_char(char c) { plain_ += c; }

    void flush() {
        if (!plain_.empty()) {
            TextParser::Token token{TextParser::Token::Kind::Text, plain_, ""};
            token.bold = bold;
            token.italic = italic;
            tokens_.push_back(token);
            plain_.clear();
        }
    }

    void add(TextParser::Token::Kind kind, const std::string& text, const std::string& value) {
        flush();
        TextParser::Token token{kind, text, value};
        token.bold = bold;
        token.italic = italic;
        tokens_.push_back(token);
    }

    bool bold = false;
    bool italic = false;

private:
    Array<TextParser::Token>& tokens_;
    std::string plain_;
};

// A [label](target) link starting at i: returns its end, or 0 when the
// brackets do not form one.
std::size_t markdown_link(const std::string& text, std::size_t i, std::string& label, std::string& target) {
    const std::size_t close = text.find(']', i + 1);
    if (close == std::string::npos || close + 1 >= text.size() || text[close + 1] != '(') {
        return 0;
    }
    const std::size_t end = text.find(')', close + 2);
    if (end == std::string::npos) {
        return 0;
    }
    label = text.substr(i + 1, close - i - 1);
    target = TextParser::trim(text.substr(close + 2, end - close - 2));
    if (label.empty() || target.empty() || label.find('\n') != std::string::npos ||
        target.find(' ') != std::string::npos) {
        return 0;
    }
    return end + 1;
}

} // namespace

Array<TextParser::Token> TextParser::tokenize(const std::string& text) {
    Array<Token> tokens;
    Builder out(tokens);

    std::size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        const bool at_word_start = i == 0 || !is_name_char(text[i - 1]);

        // **bold** and *italic*: a mark counts only when its partner follows.
        if (c == '*') {
            const bool doubled = i + 1 < text.size() && text[i + 1] == '*';
            const std::size_t width = doubled ? 2 : 1;
            bool& style = doubled ? out.bold : out.italic;
            const std::string mark = doubled ? "**" : "*";
            if (style || text.find(mark, i + width) != std::string::npos) {
                out.flush();
                style = !style;
                i += width;
                continue;
            }
        }

        // [label](target)
        if (c == '[') {
            std::string label;
            std::string target;
            const std::size_t end = markdown_link(text, i, label, target);
            if (end != 0) {
                if (target[0] == '#' && target.size() > 1) {
                    out.add(Token::Kind::Hashtag, label, lower(target.substr(1)));
                } else if (target[0] == '@' && target.size() > 1) {
                    out.add(Token::Kind::Mention, label, lower(target.substr(1)));
                } else {
                    const bool web = starts_with(target, 0, "http://") || starts_with(target, 0, "https://");
                    out.add(Token::Kind::Link, label, web ? target : "https://" + target);
                }
                i = end;
                continue;
            }
        }

        // Bare web links.
        if (at_word_start && (starts_with(text, i, "https://") || starts_with(text, i, "http://") ||
                              starts_with(text, i, "www."))) {
            std::size_t end = i;
            while (end < text.size() && is_url_char(text[end])) {
                ++end;
            }
            // Sentence punctuation after a link is not part of it.
            while (end > i && (text[end - 1] == '.' || text[end - 1] == ',' || text[end - 1] == '!' ||
                               text[end - 1] == '?')) {
                --end;
            }
            const std::string url = text.substr(i, end - i);
            if (url.size() > 8) {
                out.add(Token::Kind::Link, url, starts_with(url, 0, "www.") ? "https://" + url : url);
                i = end;
                continue;
            }
        }

        // #hashtags and @mentions.
        if ((c == '#' || c == '@') && at_word_start && i + 1 < text.size() &&
            is_name_char(text[i + 1])) {
            std::size_t end = i + 1;
            while (end < text.size() && is_name_char(text[end])) {
                ++end;
            }
            // A trailing dot ends a sentence, it is not part of the name.
            while (end > i + 1 && text[end - 1] == '.') {
                --end;
            }
            const std::string written = text.substr(i, end - i);
            out.add(c == '#' ? Token::Kind::Hashtag : Token::Kind::Mention, written, lower(written.substr(1)));
            i = end;
            continue;
        }
        out.add_char(c);
        ++i;
    }
    out.flush();
    return tokens;
}

Array<std::string> TextParser::hashtags(const std::string& text) {
    return collect(text, Token::Kind::Hashtag);
}

Array<std::string> TextParser::mentions(const std::string& text) {
    return collect(text, Token::Kind::Mention);
}

std::string TextParser::plain(const std::string& text) {
    std::string result;
    for (const Token& token : tokenize(text)) {
        result += token.text;
    }
    return result;
}

std::string TextParser::lower(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return result;
}

std::string TextParser::trim(const std::string& text) {
    std::size_t first = 0;
    std::size_t last = text.size();
    while (first < last && std::isspace(static_cast<unsigned char>(text[first]))) {
        ++first;
    }
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) {
        --last;
    }
    return text.substr(first, last - first);
}
