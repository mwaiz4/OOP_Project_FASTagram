#include "ui/views/MessageBubble.h"

#include "core/Theme.h"
#include "models/Message.h"
#include "models/PhotoMessage.h"
#include "models/TextMessage.h"
#include "ui/Paint.h"
#include "ui/views/PhotoBubble.h"
#include "ui/views/TextBubble.h"

#include <stdexcept>

MessageBubble::MessageBubble(AppContext& ctx, const Message& message, bool mine)
    : ctx_(ctx), message_(message), mine_(mine) {}

MessageBubble::~MessageBubble() = default;

int MessageBubble::message_id() const { return message_.id(); }
bool MessageBubble::padded() const { return true; }

float MessageBubble::height(float row_width) const {
    const float pad = padded() ? kPad : 0.0f;
    return content_size(row_width * 0.72f - 2.0f * pad).y + 2.0f * pad + 8.0f;
}

void MessageBubble::draw(Rectangle row) const {
    const Theme& theme = Theme::get();
    const float pad = padded() ? kPad : 0.0f;
    const Vector2 size = content_size(row.width * 0.72f - 2.0f * pad);
    const float width = size.x + 2.0f * pad;
    const float x = mine_ ? row.x + row.width - 16.0f - width : row.x + 16.0f;
    const Rectangle bubble{x, row.y + 4.0f, width, size.y + 2.0f * pad};
    if (padded()) {
        Paint::panel(bubble, mine_ ? theme.bubble_mine : theme.bubble_theirs, 18.0f);
    }
    draw_content(Rectangle{bubble.x + pad, bubble.y + pad, size.x, size.y},
                 mine_ ? theme.bubble_mine_text : theme.text);
}

MessageBubble* MessageBubble::create(AppContext& ctx, const Message& message, bool mine) {
    switch (message.type()) {
    case MessageType::Text: return new TextBubble(ctx, static_cast<const TextMessage&>(message), mine);
    case MessageType::Photo: return new PhotoBubble(ctx, static_cast<const PhotoMessage&>(message), mine);
    }
    throw std::logic_error("No bubble for this kind of message");
}
