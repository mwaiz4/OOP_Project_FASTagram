#pragma once

#include "ui/screens/Screen.h"

#include "core/Array.h"

class FollowRequest;

// Pending follow requests for a private account (R6).
class FollowRequestsScreen : public Screen {
public:
    FollowRequestsScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        FollowRequest* request;
        Rectangle area;
        Rectangle accept;
        Rectangle decline;
    };

    Array<Row> rows_;
};
