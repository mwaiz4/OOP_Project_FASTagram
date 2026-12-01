#include "core/TextParser.h"

#include <algorithm>
#include <cctype>

namespace {

bool is_name_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '.';
}

std::vector<std::string> collect(const std::string& text, TextParser::Token::Kind kind) {
    std::vector<std::string> result;
    for (const TextParser::Token& token : TextParser::tokenize(text)) {
        if (token.kind == kind &&
            std::find(result.begin(), result.end(), token.value) == result.end()) {
            result.push_back(token.value);
        }
    }
    return result;
}

} // namespace

std::vector<TextParser::Token> TextParser::tokenize(const std::string& text) {
    std::vector<Token> tokens;
    std::string plain;

    std::size_t i = 0;
    while (i < text.size()) {
        const char c = text[i];
        const bool at_word_start = i == 0 || !is_name_char(text[i - 1]);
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
            if (!plain.empty()) {
                tokens.push_back(Token{Token::Kind::Text, plain, ""});
                plain.clear();
            }
            const std::string written = text.substr(i, end - i);
            const Token::Kind kind = c == '#' ? Token::Kind::Hashtag : Token::Kind::Mention;
            tokens.push_back(Token{kind, written, lower(written.substr(1))});
            i = end;
            continue;
        }
        plain += c;
        ++i;
    }
    if (!plain.empty()) {
        tokens.push_back(Token{Token::Kind::Text, plain, ""});
    }
    return tokens;
}

std::vector<std::string> TextParser::hashtags(const std::string& text) {
    return collect(text, Token::Kind::Hashtag);
}

std::vector<std::string> TextParser::mentions(const std::string& text) {
    return collect(text, Token::Kind::Mention);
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
