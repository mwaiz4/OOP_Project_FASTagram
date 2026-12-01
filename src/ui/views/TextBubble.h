#pragma once

#include "ui/views/MessageBubble.h"

class TextMessage;

class TextBubble : public MessageBubble {
public:
    TextBubble(AppContext& ctx, const TextMessage& message, bool mine);

protected:
    Vector2 content_size(float max_width) const override;
    void draw_content(Rectangle box, Color text_color) const override;

private:
    const TextMessage& text_message_;
};
