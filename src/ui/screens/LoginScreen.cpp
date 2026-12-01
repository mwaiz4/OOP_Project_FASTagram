#include "ui/screens/LoginScreen.h"

#include "core/AppError.h"
#include "core/EventBus.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/UserManager.h"
#include "ui/Icons.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>

LoginScreen::LoginScreen(AppContext& ctx, ScreenManager& screens, bool adding_account)
    : Screen(ctx, screens), adding_(adding_account), username_("Username", 20), password_("Password", 64),
      login_("Log in"), signup_("Create an account", Button::Style::Outline) {
    password_.set_password(true);
    password_.set_on_submit([this]() { log_in(); });
    username_.set_on_submit([this]() { password_.focus(); });
    username_.focus();
}

std::string LoginScreen::title() const { return adding_ ? "Add an account" : ""; }
bool LoginScreen::shows_bottom_bar() const { return false; }

void LoginScreen::log_in() {
    try {
        const Account* account = ctx_.users.log_in(username_.text(), password_.text());
        ctx_.session.log_in(account->id());  // the session remembers who is signed in
        AppEvent event(EventType::LoggedIn);
        event.actor_id = account->id();
        ctx_.events.publish(event);
        screens_.show_main();
        screens_.toast("Welcome, " + account->display_name());
    } catch (const AppError& error) {
        error_ = error.what();
        password_.clear();
        password_.focus();
    }
}

void LoginScreen::update(float seconds) {
    const Rectangle c = content();
    const float width = std::min(c.width - 64.0f, 360.0f);
    const float x = c.x + (c.width - width) / 2.0f;
    const float y = c.y + 190.0f;
    username_.set_bounds(Rectangle{x, y, width, 46.0f});
    password_.set_bounds(Rectangle{x, y + 58.0f, width, 46.0f});
    login_.set_bounds(Rectangle{x, y + 128.0f, width, 46.0f});
    signup_.set_bounds(Rectangle{x, y + 212.0f, width, 46.0f});

    username_.update(seconds);
    password_.update(seconds);
    login_.update(seconds);
    signup_.update(seconds);
    if (login_.clicked()) {
        log_in();
    }
    if (signup_.clicked()) {
        screens_.open_signup();
    }
}

void LoginScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    const float center = c.x + c.width / 2.0f;
    Icons::draw_logo(Vector2{center, c.y + 62.0f}, 64.0f, theme.accent, theme.text);
    Typography::draw_centered("FASTagram", Rectangle{c.x, c.y + 104.0f, c.width, 36.0f}, 32.0f, theme.text, true);
    Typography::draw_centered("A desktop social app for campus life", Rectangle{c.x, c.y + 142.0f, c.width, 20.0f},
                              15.0f, theme.text_muted);
    username_.draw();
    password_.draw();
    login_.draw();
    Typography::draw_centered("or", Rectangle{c.x, login_.bounds().y + 54.0f, c.width, 20.0f}, 14.0f,
                              theme.text_muted);
    signup_.draw();
    if (!error_.empty()) {
        Typography::draw_centered(error_, Rectangle{c.x, password_.bounds().y + 50.0f, c.width, 18.0f}, 14.0f,
                                  theme.danger);
    }
    const float hint_y = c.y + c.height - 78.0f;
    Typography::draw_centered("Sample accounts: ayesha, hamza.k, sara, drkhan, robotics, admin",
                              Rectangle{c.x, hint_y, c.width, 18.0f}, 13.0f, theme.text_muted);
    Typography::draw_centered("Password for all of them: password123", Rectangle{c.x, hint_y + 22.0f, c.width, 18.0f},
                              13.0f, theme.text_muted);
}
