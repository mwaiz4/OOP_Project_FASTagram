#include "ui/views/PhotoBubble.h"

#include "core/Theme.h"
#include "models/PhotoMessage.h"
#include "services/AppContext.h"
#include "ui/Paint.h"

#include <algorithm>

PhotoBubble::PhotoBubble(AppContext& ctx, const PhotoMessage& message, bool mine)
    : MessageBubble(ctx, message, mine), photo_message_(message) {}

bool PhotoBubble::padded() const { return false; }

Vector2 PhotoBubble::content_size(float max_width) const {
    const float side = std::min(200.0f, max_width);
    return Vector2{side, side};
}

void PhotoBubble::draw_content(Rectangle box, Color) const {
    Paint::picture(ctx_.images, photo_message_.image(), box);
    Paint::outline(box, Theme::get().border, 4.0f, 1.0f);
}
