#include "ui/DesktopAlerts.h"

#include "raylib.h"

#include "core/AppEvent.h"
#include "platform/DesktopNotifier.h"
#include "services/AppContext.h"

#include <algorithm>

DesktopAlerts::DesktopAlerts(AppContext& ctx, bool enabled)
    : ctx_(ctx), notifier_(new DesktopNotifier(GetWindowHandle())), enabled_(enabled) {}

DesktopAlerts::~DesktopAlerts() = default;

bool DesktopAlerts::enabled() const { return enabled_; }
void DesktopAlerts::set_enabled(bool enabled) { enabled_ = enabled; }
bool DesktopAlerts::available() const { return notifier_->available(); }

bool DesktopAlerts::for_someone_here(int account_id) const {
    const auto& open = ctx_.session.open_accounts();
    return std::find(open.begin(), open.end(), account_id) != open.end();
}

void DesktopAlerts::on_event(const AppEvent& event) {
    // Only while the person is looking elsewhere: in the window, the
    // notification list and the unread badge already tell them.
    if (!enabled_ || (IsWindowFocused() && !IsWindowMinimized())) {
        return;
    }
    if (event.type == EventType::NotificationAdded && for_someone_here(event.target_user_id)) {
        notifier_->show("FASTagram", event.detail);
    } else if (event.type == EventType::MessageSent && for_someone_here(event.target_user_id)) {
        notifier_->show("New message", ctx_.users.name_of(event.actor_id) + " sent you a message");
    }
}
