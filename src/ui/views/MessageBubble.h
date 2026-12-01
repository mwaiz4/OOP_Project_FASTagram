#pragma once

#include "raylib.h"

class Message;
struct AppContext;

// The view of one chat message (M2). The bubble sits right for my messages
// and left for theirs; each kind of message fills it in its own way, so the
// chat screen never checks which kind it holds.
class MessageBubble {
public:
    // Factory: picks the bubble view for a message kind, in one place.
    // Caller owns the result.
    static MessageBubble* create(AppContext& ctx, const Message& message, bool mine);

    MessageBubble(AppContext& ctx, const Message& message, bool mine);
    virtual ~MessageBubble();

    MessageBubble(const MessageBubble&) = delete;
    MessageBubble& operator=(const MessageBubble&) = delete;

    int message_id() const;
    float height(float row_width) const;
    void draw(Rectangle row) const;

protected:
    static constexpr float kPad = 12.0f;

    virtual Vector2 content_size(float max_width) const = 0;
    virtual void draw_content(Rectangle box, Color text_color) const = 0;
    virtual bool padded() const;

    AppContext& ctx_;
    const Message& message_;
    bool mine_;
};
