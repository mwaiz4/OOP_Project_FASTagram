#pragma once

class Message;
class MessageBubble;
struct AppContext;

// Picks the bubble view for a message kind, in one place.
class BubbleFactory {
public:
    BubbleFactory() = delete;
    static MessageBubble* create(AppContext& ctx, const Message& message, bool mine);  // caller owns it
};
