#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"

#include "core/Array.h"

// Switch between signed-in accounts without a password (A7). The Session
// owns the list; switching is one call on it.
class AccountSwitcherScreen : public Screen {
public:
    AccountSwitcherScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        int account_id;
        Rectangle area;
    };

    Array<Row> rows_;
    Button add_;
};
