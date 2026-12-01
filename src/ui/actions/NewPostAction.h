#pragma once

#include "ui/actions/Action.h"

// Ctrl+N and the plus tab.
class NewPostAction : public Action {
public:
    std::string name() const override;
    void run(ScreenManager& screens) override;
};
