#pragma once

#include "ui/views/MessageBubble.h"

class PhotoMessage;

class PhotoBubble : public MessageBubble {
public:
    PhotoBubble(AppContext& ctx, const PhotoMessage& message, bool mine);

protected:
    Vector2 content_size(float max_width) const override;
    void draw_content(Rectangle box, Color text_color) const override;
    bool padded() const override;

private:
    const PhotoMessage& photo_message_;
};
