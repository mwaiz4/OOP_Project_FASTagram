#include "ui/actions/FullscreenAction.h"

#include "raylib.h"

std::string FullscreenAction::name() const { return "Full screen"; }

void FullscreenAction::run(ScreenManager&) {
    // Borderless full screen keeps the desktop resolution unchanged.
    ToggleBorderlessWindowed();
}
