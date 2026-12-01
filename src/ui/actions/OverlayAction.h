#pragma once

#include "ui/actions/Action.h"

// F1 and the Settings switch: outlines every widget and layout region.
class OverlayAction : public Action {
public:
    std::string name() const override;
    void run(ScreenManager& screens) override;
};
