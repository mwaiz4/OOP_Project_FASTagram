#pragma once

#include "ui/actions/Action.h"

// Esc and the back arrow.
class BackAction : public Action {
public:
    std::string name() const override;
    void run(ScreenManager& screens) override;
};
