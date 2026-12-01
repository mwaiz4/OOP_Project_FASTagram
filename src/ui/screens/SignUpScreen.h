#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/TextBox.h"

#include <vector>

// The sign-up form (A1, A3, X1). Students give a roll number, which the
// RollNumber class checks; the account classes check everything else.
class SignUpScreen : public Screen {
public:
    SignUpScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    bool shows_bottom_bar() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    enum class Kind { Student, Faculty, Society };

    void create();
    void select(Kind kind);

    Kind kind_;
    std::vector<Chip> kinds_;
    TextBox username_;
    TextBox name_;
    TextBox password_;
    TextBox extra_;
    Button create_;
    std::string error_;
};
