#include "services/SearchQuery.h"

#include "core/TextParser.h"

SearchQuery::SearchQuery(const std::string& text)
    : text_(TextParser::lower(TextParser::trim(text))) {
    while (!text_.empty() && (text_[0] == '@' || text_[0] == '#')) {
        text_.erase(0, 1);
    }
}

const std::string& SearchQuery::text() const { return text_; }
bool SearchQuery::empty() const { return text_.empty(); }

int SearchQuery::score(const std::string& field) const {
    if (text_.empty()) {
        return 0;
    }
    const std::string value = TextParser::lower(field);
    if (value == text_) {
        return 3;
    }
    if (value.rfind(text_, 0) == 0) {
        return 2;
    }
    return value.find(text_) != std::string::npos ? 1 : 0;
}

bool operator==(const SearchQuery& lhs, const SearchQuery& rhs) { return lhs.text_ == rhs.text_; }
bool operator!=(const SearchQuery& lhs, const SearchQuery& rhs) { return !(lhs == rhs); }
