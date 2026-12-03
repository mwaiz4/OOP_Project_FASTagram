#pragma once

#include "ui/screens/Screen.h"
#include "ui/views/PostList.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/ScrollView.h"

#include "core/Array.h"

// 10 · Campus board (X2, X4): notices and lost-and-found items with their
// status. (The Events column belongs to optional feature X3.)
class CampusBoardScreen : public Screen {
public:
    CampusBoardScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    Array<Chip> tabs_;
    int tab_;
    Button new_;
    ScrollView scroll_;
    PostList list_;
};
