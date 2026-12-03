#include "core/EventBus.h"
#include "core/Array.h"

#include "core/EventListener.h"

#include <algorithm>

void EventBus::subscribe(EventListener* listener) {
    if (listener != nullptr &&
        std::find(listeners_.begin(), listeners_.end(), listener) == listeners_.end()) {
        listeners_.push_back(listener);
    }
}

void EventBus::unsubscribe(EventListener* listener) {
    listeners_.erase(std::remove(listeners_.begin(), listeners_.end(), listener),
                     listeners_.end());
}

void EventBus::publish(const AppEvent& event) {
    // A listener may publish further events while handling this one, so walk
    // over a copy of the list.
    const Array<EventListener*> snapshot = listeners_;
    for (EventListener* listener : snapshot) {
        listener->on_event(event);
    }
}

std::size_t EventBus::listener_count() const {
    return listeners_.size();
}
