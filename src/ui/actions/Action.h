#pragma once

#include <string>

class ScreenManager;

// Something the user can trigger (T3). Keyboard shortcuts and on-screen
// controls hold the same action objects: one action, two triggers.
class Action {
public:
    virtual ~Action() = default;
    virtual std::string name() const = 0;
    virtual void run(ScreenManager& screens) = 0;
};
