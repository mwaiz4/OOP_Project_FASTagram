#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/ScrollView.h"

#include "core/Array.h"

// The Admin's report queue (I5). The screen only shows what ReportQueue
// hands it; the queue itself refuses anyone who is not an Admin.
class ReportsScreen : public Screen {
public:
    ReportsScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        int report_id;
        int post_id;
        Rectangle area;
        Rectangle view;
        Rectangle remove;
        Rectangle dismiss;
    };

    ScrollView scroll_;
    Array<Row> rows_;
    bool allowed_;
};
