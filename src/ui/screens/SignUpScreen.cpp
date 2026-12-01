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
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

SignUpScreen::SignUpScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), kind_(Kind::Student), username_("Username (a-z, 0-9, . and _)", 20),
      name_("Display name", 40), password_("Password (at least 6 characters)", 64), extra_("", 150),
      create_("Create account") {
    kinds_.emplace_back("Student");
    kinds_.emplace_back("Faculty");
    kinds_.emplace_back("Society");
    password_.set_password(true);
    select(Kind::Student);
    username_.focus();
}

std::string SignUpScreen::title() const { return "Create an account"; }
bool SignUpScreen::shows_bottom_bar() const { return false; }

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
    const float x = c.x + 32.0f;
    const float width = c.width - 64.0f;
    float y = c.y + 64.0f;
    float chip_x = x;
    for (Chip& chip : kinds_) {
        chip.set_bounds(Rectangle{chip_x, y, chip.preferred_width(), 34.0f});
        chip_x += chip.preferred_width() + 8.0f;
        chip.update(seconds);
    }
    for (std::size_t i = 0; i < kinds_.size(); ++i) {
        if (kinds_[i].clicked()) {
            select(static_cast<Kind>(i));
        }
    }
    y += 58.0f;
    for (TextBox* box : {&username_, &name_, &password_, &extra_}) {
        box->set_bounds(Rectangle{x, y, width, 46.0f});
        box->update(seconds);
        y += 58.0f;
    }
    create_.set_bounds(Rectangle{x, y + 18.0f, width, 46.0f});
    create_.update(seconds);
    if (create_.clicked() || extra_.submitted()) {
        create();
    }
}

void SignUpScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    Typography::draw("I am a", c.x + 32.0f, c.y + 30.0f, 15.0f, theme.text_muted, true);
    for (const Chip& chip : kinds_) {
        chip.draw();
    }
    username_.draw();
    name_.draw();
    password_.draw();
    extra_.draw();
    create_.draw();
    if (!error_.empty()) {
        Typography::draw_wrapped(error_, c.x + 32.0f, create_.bounds().y + 60.0f, c.width - 64.0f, 14.0f, theme.danger);
    }
    const char* note = kind_ == Kind::Student ? "Roll numbers use the campus format: letter, batch year, dash, four digits."
                       : kind_ == Kind::Faculty ? "Faculty accounts can publish notices pinned above every feed."
                                                : "Society accounts get a members page and can publish notices.";
    Typography::draw_wrapped(note, c.x + 32.0f, c.y + c.height - 60.0f, c.width - 64.0f, 13.0f, theme.text_muted);
}
