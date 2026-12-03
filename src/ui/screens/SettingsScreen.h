#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Toggle.h"

#include <functional>
#include <string>
#include "core/Array.h"

// 11 · Settings (T1, T2, T3, A5, A7, I5). Theme and window switches run the
// same Action objects as the keyboard shortcuts; account rows open their
// screens. An Admin also gets the report queue row (asked of the account).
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
        std::function<void()> open;  // what a click does
        Rectangle area;
    };

    Toggle dark_;
    Toggle fullscreen_;
    Toggle overlay_;
    Toggle desktop_;  // operating-system notifications (B9)
    Toggle private_;
    Button log_out_;
    ScrollView scroll_;
    Array<LinkRow> links_;
    Array<float> section_y_;
};
