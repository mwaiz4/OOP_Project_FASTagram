#include "ui/actions/OverlayAction.h"

#include "ui/Layout.h"

std::string OverlayAction::name() const { return "Layout overlay"; }
void OverlayAction::run(ScreenManager&) { Layout::toggle_overlay(); }
