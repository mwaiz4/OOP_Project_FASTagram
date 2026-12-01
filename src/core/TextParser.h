#pragma once

#include <string>
#include <vector>

// The one text parser of the program (P6, Q2). It splits text into plain
// runs, #hashtags and @mentions. Captions, comments, search and the tag index
// all reuse it, so there is never a second parser in some screen.
class TextParser {
public:
    struct Token {
        enum class Kind { Text, Hashtag, Mention };
        Kind kind;
        std::string text;   // as written, including the # or @
        std::string value;  // lower-case name without the # or @ (empty for Text)
    };

    static std::vector<Token> tokenize(const std::string& text);
    static std::vector<std::string> hashtags(const std::string& text);  // unique, lower case
    static std::vector<std::string> mentions(const std::string& text);  // unique, lower case
    static std::string lower(const std::string& text);
    static std::string trim(const std::string& text);
};
