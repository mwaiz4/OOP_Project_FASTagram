#pragma once

#include "core/EventListener.h"

#include <map>

// The number on the bell of the bottom bar (F6, advanced). It is a listener:
// NotificationManager announces UnreadChanged whenever someone's count
// changes and the badge remembers it, so the bar never asks the manager for
// a count while drawing.
class UnreadBadge : public EventListener {
public:
    void on_event(const AppEvent& event) override;
    int count_for(int account_id) const;  // 0 when nothing was heard

private:
    std::map<int, int> counts_;  // account Id -> unread count last announced
};
