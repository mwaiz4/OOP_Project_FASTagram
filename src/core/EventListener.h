#pragma once

#include "core/AppEvent.h"

// Anything that wants to hear about events implements this interface and
// subscribes to the EventBus. The module raising the event never needs to
// know who is listening, which keeps interaction and notifications from
// including each other.
class EventListener {
public:
    virtual ~EventListener() = default;
    virtual void on_event(const AppEvent& event) = 0;
};
