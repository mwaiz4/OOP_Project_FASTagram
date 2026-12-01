#pragma once

#include "core/AppEvent.h"

#include <vector>

class EventListener;

// Delivers each published event to every subscribed listener, in the order
// they subscribed. The bus does NOT own its listeners; whoever creates a
// listener keeps it alive and unsubscribes it before destroying it.
class EventBus {
public:
    void subscribe(EventListener* listener);
    void unsubscribe(EventListener* listener);
    void publish(const AppEvent& event);
    std::size_t listener_count() const;

private:
    std::vector<EventListener*> listeners_;
};
