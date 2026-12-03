#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

#include "core/Array.h"

class Notification;

// 09 · Notifications (N1, N2). Every kind with its own icon; a click marks
// the row read and goes where the notification itself says.
class NotificationScreen : public Screen {
public:
    NotificationScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        Notification* notification;
        Rectangle area;
    };

    Button mark_all_;
    Button clear_;
    ScrollView scroll_;
    Array<Row> rows_;
};
