#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"

#include "core/Array.h"

#include <string>

// 01 · Login (A2). Also used to add a second signed-in account (A7).
//
// It lays out the whole window like a desktop social-media sign-in page: on a
// wide window a phone showing the app sits on the left and the sign-in card
// on the right, with a second card below it for signing up and a footer at the
// bottom. On a narrow window only the cards remain, centred.
class LoginScreen : public Screen {
public:
    LoginScreen(AppContext& ctx, ScreenManager& screens, bool adding_account);

    std::string title() const override;
    bool shows_bottom_bar() const override;
    bool full_window() const override;
    void on_show() override;
    void update(float seconds) override;
    void draw() const override;

private:
    static constexpr float kCardWidth = 350.0f;
    static constexpr float kPhoneWidth = 300.0f;
    static constexpr float kGap = 40.0f;

    void log_in();
    void choose_sample();
    void layout();
    void draw_phone(Rectangle phone, bool front) const;

    bool adding_;
    TextBox username_;
    TextBox password_;
    Button show_;
    Button login_;
    Button sample_;
    Button signup_;
    std::string error_;
    Array<std::string> art_;
    Array<std::string> grid_;
    float clock_;

    // Set by layout() each frame and used by draw().
    bool wide_;
    Rectangle main_card_;
    Rectangle signup_card_;
    Rectangle front_phone_;
    Rectangle back_phone_;
    float logo_y_;
    float or_y_;
    float footer_y_;
};
