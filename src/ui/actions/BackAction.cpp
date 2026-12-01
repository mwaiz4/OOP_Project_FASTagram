#include "ui/actions/BackAction.h"

#include "ui/screens/ScreenManager.h"

std::string BackAction::name() const { return "Back"; }
void BackAction::run(ScreenManager& screens) { screens.back(); }
