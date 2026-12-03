#include "ui/screens/SignUpScreen.h"

#include "core/AppError.h"
#include "core/EventBus.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "models/FacultyAccount.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"
#include "services/AppContext.h"
#include "services/UserManager.h"
#include "ui/Icons.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>

SignUpScreen::SignUpScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), kind_(Kind::Student), username_("Username (a-z, 0-9, . and _)", 20),
      name_("Display name", 40), password_("Password (at least 6 characters)", 64), extra_("", 150),
      create_("Sign up"), login_("Log in", Button::Style::Ghost), card_{0, 0, 0, 0}, login_card_{0, 0, 0, 0} {
    login_.set_font_size(15.0f);
    kinds_.emplace_back("Student");
    kinds_.emplace_back("Faculty");
    kinds_.emplace_back("Society");
    password_.set_password(true);
    select(Kind::Student);
    username_.focus();
}

std::string SignUpScreen::title() const { return "Create an account"; }
bool SignUpScreen::shows_bottom_bar() const { return false; }
bool SignUpScreen::full_window() const { return true; }

void SignUpScreen::select(Kind kind) {
    kind_ = kind;
    for (std::size_t i = 0; i < kinds_.size(); ++i) {
        kinds_[i].set_selected(static_cast<int>(i) == static_cast<int>(kind));
    }
    switch (kind) {
    case Kind::Student: extra_.set_placeholder("Roll number, e.g. i26-1234"); extra_.set_max_length(8); break;
    case Kind::Faculty: extra_.set_placeholder("Department"); extra_.set_max_length(60); break;
    case Kind::Society: extra_.set_placeholder("What is the society about?"); extra_.set_max_length(150); break;
    }
    extra_.clear();
}

void SignUpScreen::create() {
    try {
        const Account* account = nullptr;
        switch (kind_) {
        case Kind::Student:
            account = ctx_.users.sign_up_student(username_.text(), name_.text(), password_.text(), extra_.text());
            break;
        case Kind::Faculty:
            account = ctx_.users.sign_up_faculty(username_.text(), name_.text(), password_.text(), extra_.text());
            break;
        case Kind::Society:
            account = ctx_.users.sign_up_society(username_.text(), name_.text(), password_.text(), extra_.text());
            break;
        }
        ctx_.session.log_in(account->id());
        AppEvent event(EventType::LoggedIn);
        event.actor_id = account->id();
        ctx_.events.publish(event);
        screens_.show_main();
        screens_.toast("Welcome to FASTagram, " + account->display_name() + "!");
    } catch (const AppError& error) {
        error_ = error.what();  // the rule that failed, word for word
    }
}

void SignUpScreen::update(float seconds) {
    const Rectangle c = content();
    const float card_width = std::min(350.0f, c.width - 32.0f);
    const float card_height = 480.0f;
    const float total = card_height + 12.0f + 64.0f;
    const float card_x = c.x + (c.width - card_width) / 2.0f;
    const float card_y = c.y + std::max(16.0f, (c.height - total) / 2.0f);
    card_ = Rectangle{card_x, card_y, card_width, card_height};
    login_card_ = Rectangle{card_x, card_y + card_height + 12.0f, card_width, 64.0f};

    const float x = card_x + 36.0f;
    const float width = card_width - 72.0f;
    float y = card_y + 128.0f;
    float chips_width = -8.0f;
    for (const Chip& chip : kinds_) {
        chips_width += chip.preferred_width() + 8.0f;
    }
    float chip_x = card_x + (card_width - chips_width) / 2.0f;
    for (Chip& chip : kinds_) {
        chip.set_bounds(Rectangle{chip_x, y, chip.preferred_width(), 32.0f});
        chip_x += chip.preferred_width() + 8.0f;
        chip.update(seconds);
    }
    for (std::size_t i = 0; i < kinds_.size(); ++i) {
        if (kinds_[i].clicked()) {
            select(static_cast<Kind>(i));
        }
    }
    y += 48.0f;
    for (TextBox* box : {&username_, &name_, &password_, &extra_}) {
        box->set_bounds(Rectangle{x, y, width, 40.0f});
        box->update(seconds);
        y += 48.0f;
    }
    create_.set_bounds(Rectangle{x, y + 8.0f, width, 36.0f});
    create_.update(seconds);
    if (create_.clicked() || extra_.submitted()) {
        create();
    }

    const float lead = Typography::measure("Have an account? ", 15.0f);
    const float action = Typography::measure("Log in", 15.0f, true) + 16.0f;
    login_.set_bounds(Rectangle{card_x + (card_width - lead - action) / 2.0f + lead - 8.0f, login_card_.y + 13.0f,
                                action, 34.0f});
    login_.update(seconds);
    if (login_.clicked()) {
        screens_.back();
    }
}

void SignUpScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    DrawRectangleRec(c, theme.background);
    Paint::panel(card_, theme.surface, 4.0f);
    Paint::outline(card_, theme.border, 4.0f, 1.0f);
    const float center = card_.x + card_.width / 2.0f;
    const float word = Typography::measure("FASTagram", 34.0f, true);
    Icons::draw_logo(Vector2{center - word / 2.0f - 6.0f, card_.y + 58.0f}, 40.0f, theme.accent, theme.text);
    Typography::draw("FASTagram", center - word / 2.0f + 20.0f, card_.y + 39.0f, 34.0f, theme.text, true);
    Typography::draw_centered("Sign up to share campus life.", Rectangle{card_.x, card_.y + 88.0f, card_.width, 20.0f},
                              15.0f, theme.text_muted);
    for (const Chip& chip : kinds_) {
        chip.draw();
    }
    username_.draw();
    name_.draw();
    password_.draw();
    extra_.draw();
    create_.draw();
    const float text_x = card_.x + 36.0f;
    const float text_width = card_.width - 72.0f;
    const float below = create_.bounds().y + 50.0f;
    if (!error_.empty()) {
        Typography::draw_wrapped(error_, text_x, below, text_width, 14.0f, theme.danger);
    } else {
        const char* note = kind_ == Kind::Student ? "Roll numbers use the campus format: letter, batch year, dash, four digits."
                           : kind_ == Kind::Faculty ? "Faculty accounts can publish notices pinned above every feed."
                                                    : "Society accounts get a members page and can publish notices.";
        Typography::draw_wrapped(note, text_x, below, text_width, 13.0f, theme.text_muted);
    }

    Paint::panel(login_card_, theme.surface, 4.0f);
    Paint::outline(login_card_, theme.border, 4.0f, 1.0f);
    Typography::draw("Have an account?", login_.bounds().x - Typography::measure("Have an account? ", 15.0f) + 8.0f,
                     login_.bounds().y + 9.0f, 15.0f, theme.text);
    login_.draw();
}
