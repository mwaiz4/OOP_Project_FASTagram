#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"

// 01 · Login (A2). Also used to add a second signed-in account (A7).
class LoginScreen : public Screen {
public:
    LoginScreen(AppContext& ctx, ScreenManager& screens, bool adding_account);

    std::string title() const override;
    bool shows_bottom_bar() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    void log_in();

    bool adding_;
    TextBox username_;
    TextBox password_;
    Button login_;
    Button signup_;
    std::string error_;
};
