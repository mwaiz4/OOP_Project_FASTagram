#include "ui/views/UnreadBadge.h"

#include "core/AppEvent.h"

void UnreadBadge::on_event(const AppEvent& event) {
    if (event.type == EventType::UnreadChanged) {
        counts_[event.target_user_id] = event.count;
    } else if (event.type == EventType::AccountDeleted) {
        counts_.erase(event.actor_id);
    }
}

int UnreadBadge::count_for(int account_id) const {
    const auto found = counts_.find(account_id);
    return found == counts_.end() ? 0 : found->second;
}
