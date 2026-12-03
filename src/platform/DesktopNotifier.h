#pragma once

#include <string>

// Shows operating-system notifications (B9). On Windows the program adds one
// icon to the notification area and shows each message as a balloon, which
// Windows 10 and 11 present as a toast in the Action Center. The icon is
// removed when the notifier is destroyed. On other systems show() does
// nothing and returns false.
//
// Ownership: the notifier owns its tray icon; it is not copyable.
class DesktopNotifier {
public:
    // window_handle is the native window (raylib's GetWindowHandle()).
    explicit DesktopNotifier(void* window_handle);
    ~DesktopNotifier();

    DesktopNotifier(const DesktopNotifier&) = delete;
    DesktopNotifier& operator=(const DesktopNotifier&) = delete;

    // Text is UTF-8. Returns false when the system refused.
    bool show(const std::string& title, const std::string& message);
    bool available() const;

private:
    void* window_;
    bool icon_added_;
};
