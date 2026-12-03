#pragma once

#include "core/EventListener.h"

#include <memory>

class DesktopNotifier;
struct AppContext;

// Turns the program's own notifications into operating-system notifications
// (B9). It is one more listener on the event bus: when a notification or a
// message arrives for an account that is signed in here, and the window is
// not in front, it asks the DesktopNotifier to show it. The notification and
// chat modules never know it exists.
//
// Ownership: owns its DesktopNotifier (and so the tray icon).
class DesktopAlerts : public EventListener {
public:
    DesktopAlerts(AppContext& ctx, bool enabled);
    ~DesktopAlerts() override;

    DesktopAlerts(const DesktopAlerts&) = delete;
    DesktopAlerts& operator=(const DesktopAlerts&) = delete;

    void on_event(const AppEvent& event) override;

    bool enabled() const;
    void set_enabled(bool enabled);
    bool available() const;  // false when the system offers no notifications

private:
    bool for_someone_here(int account_id) const;

    AppContext& ctx_;
    std::unique_ptr<DesktopNotifier> notifier_;
    bool enabled_;
};
