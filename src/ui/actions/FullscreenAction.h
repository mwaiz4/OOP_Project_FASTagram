#pragma once

#include "ui/actions/Action.h"

// F11 and the Settings switch.
class FullscreenAction : public Action {
public:
    std::string name() const override;
    void run(ScreenManager& screens) override;
};
