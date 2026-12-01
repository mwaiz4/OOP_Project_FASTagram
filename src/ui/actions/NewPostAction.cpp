#include "ui/actions/NewPostAction.h"

#include "ui/screens/ScreenManager.h"

std::string NewPostAction::name() const { return "New post"; }

void NewPostAction::run(ScreenManager& screens) {
    if (screens.in_main()) {
        screens.go_tab(Tab::NewPost);
    }
}
