#include "ui/views/BubbleFactory.h"

#include "models/PhotoMessage.h"
#include "models/TextMessage.h"
#include "ui/views/PhotoBubble.h"
#include "ui/views/TextBubble.h"

#include <stdexcept>

MessageBubble* BubbleFactory::create(AppContext& ctx, const Message& message, bool mine) {
    switch (message.type()) {
    case MessageType::Text: return new TextBubble(ctx, static_cast<const TextMessage&>(message), mine);
    case MessageType::Photo: return new PhotoBubble(ctx, static_cast<const PhotoMessage&>(message), mine);
    }
    throw std::logic_error("No bubble for this kind of message");
}
