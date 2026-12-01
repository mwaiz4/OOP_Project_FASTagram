#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Toggle.h"

#include <string>
#include <vector>

// 11 · Settings (T1, T2, T3, A5, A7). Theme and window switches run the same
// Action objects as the keyboard shortcuts; account rows open their screens.
class SettingsScreen : public Screen {
public:
    SettingsScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct LinkRow {
        std::string label;
        std::string detail;
        Rectangle area;
    };

    Toggle dark_;
    Toggle fullscreen_;
    Toggle overlay_;
    Toggle private_;
    Button log_out_;
    ScrollView scroll_;
    std::vector<LinkRow> links_;
    std::vector<float> section_y_;
};
