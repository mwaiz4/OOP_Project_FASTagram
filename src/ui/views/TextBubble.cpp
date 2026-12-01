#include "ui/views/TextBubble.h"

#include "models/TextMessage.h"
#include "ui/Typography.h"

#include <algorithm>

TextBubble::TextBubble(AppContext& ctx, const TextMessage& message, bool mine)
    : MessageBubble(ctx, message, mine), text_message_(message) {}

Vector2 TextBubble::content_size(float max_width) const {
    const auto lines = Typography::wrap(text_message_.text(), 15.0f, max_width);
    float width = 0.0f;
    for (const std::string& line : lines) {
        width = std::max(width, Typography::measure(line, 15.0f));
    }
    return Vector2{width + 2.0f, static_cast<float>(lines.size()) * Typography::line_height(15.0f)};
}

void TextBubble::draw_content(Rectangle box, Color text_color) const {
    Typography::draw_wrapped(text_message_.text(), box.x, box.y, box.width + 1.0f, 15.0f, text_color);
}
