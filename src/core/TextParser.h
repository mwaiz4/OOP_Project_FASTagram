#pragma once

#include "core/Array.h"

#include <string>

// The one text parser of the program (P6, Q2, B8). It splits text into plain
// runs, #hashtags, @mentions and web links, and reads the rich-text marks
// people may type in captions, comments and messages:
//
//   **bold**   *italic*   [label](https://example.com)   [label](#tag)
//   [label](@name)   and bare links such as https://example.com
//
// Captions, comments, search and the tag index all reuse it, so there is
// never a second parser in some screen. A mark without its closing partner
// stays as ordinary text.
class TextParser {
public:
    struct Token {
        enum class Kind { Text, Hashtag, Mention, Link };
        Kind kind;
        std::string text;   // what is shown (a link's label; a tag keeps its #)
        std::string value;  // lower-case tag or name without # or @, or a URL (empty for Text)
        bool bold = false;
        bool italic = false;
    };

    static Array<Token> tokenize(const std::string& text);
    static Array<std::string> hashtags(const std::string& text);  // unique, lower case
    static Array<std::string> mentions(const std::string& text);  // unique, lower case
    // The text as it reads on screen: marks removed, link labels kept. Used
    // where text is shown on one line or searched.
    static std::string plain(const std::string& text);
    static std::string lower(const std::string& text);
    static std::string trim(const std::string& text);
};
