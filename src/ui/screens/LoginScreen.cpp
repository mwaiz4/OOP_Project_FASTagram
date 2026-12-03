#include "ui/screens/LoginScreen.h"

#include "core/AppError.h"
#include "core/EventBus.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/ImageStore.h"
#include "services/UserManager.h"
#include "ui/Icons.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

const char* const kSampleUsers[] = {"ayesha", "hamza.k", "sara", "drkhan", "robotics", "admin"};
const char* const kSamplePassword = "password123";

constexpr float kField = 40.0f;
constexpr float kMainCardHeight = 392.0f;
constexpr float kSignupCardHeight = 64.0f;
constexpr float kFooter = 56.0f;

} // namespace

LoginScreen::LoginScreen(AppContext& ctx, ScreenManager& screens, bool adding_account)
    : Screen(ctx, screens), adding_(adding_account), username_("Username", 20), password_("Password", 64),
      show_("Show", Button::Style::Ghost), login_("Log in"), sample_("Log in with a sample account", Button::Style::Ghost),
      signup_(adding_account ? "Cancel" : "Sign up", Button::Style::Ghost), clock_(0.0f), wide_(false),
      main_card_{0, 0, 0, 0}, signup_card_{0, 0, 0, 0}, front_phone_{0, 0, 0, 0}, back_phone_{0, 0, 0, 0},
      logo_y_(0.0f), or_y_(0.0f), footer_y_(0.0f) {
    password_.set_password(true);
    password_.set_on_submit([this]() { log_in(); });
    username_.set_on_submit([this]() { password_.focus(); });
    username_.focus();
    show_.set_font_size(14.0f);
    sample_.set_font_size(15.0f);
    signup_.set_font_size(15.0f);
}

std::string LoginScreen::title() const { return adding_ ? "Add an account" : ""; }
bool LoginScreen::shows_bottom_bar() const { return false; }
bool LoginScreen::full_window() const { return true; }

void LoginScreen::on_show() {
    art_ = ctx_.images.list("art");     // the campus photos for the front phone
    // The grid behind it: the sample post photos (not people's own posts).
    grid_.clear();
    for (const std::string& name : ctx_.images.list("posts")) {
        if (name.rfind("posts/sample_", 0) == 0) {
            grid_.push_back(name);
        }
    }
}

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

void LoginScreen::choose_sample() {
    // The sample campus: one tap fills the form and signs in.
    Array<std::pair<std::string, std::function<void()>>> options;
    for (const char* username : kSampleUsers) {
        const Account* account = ctx_.users.find_by_username(username);
        if (account == nullptr || !account->can_sign_in()) {
            continue;
        }
        const std::string name = username;
        options.emplace_back(account->display_name() + "  (@" + name + ", " + account->badge() + ")",
                             [this, name]() {
                                 username_.set_text(name);
                                 password_.set_text(kSamplePassword);
                                 log_in();
                             });
    }
    if (options.empty()) {
        screens_.toast("The sample accounts have been removed");
        return;
    }
    screens_.choices("Log in as", options);
}

void LoginScreen::layout() {
    const Rectangle c = content();
    // The phone appears only when the window is wide and tall enough for it.
    const float phone_height = std::min(600.0f, c.height - kFooter - 48.0f);
    wide_ = c.width >= kPhoneWidth + kGap + kCardWidth + 120.0f && phone_height >= 480.0f;
    const float card_width = std::min(kCardWidth, c.width - 32.0f);
    const float block_width = wide_ ? kPhoneWidth + 60.0f + kGap + card_width : card_width;
    const float column_height = kMainCardHeight + 12.0f + kSignupCardHeight;
    const float block_height = wide_ ? std::max(phone_height, column_height) : column_height;

    const float left = c.x + (c.width - block_width) / 2.0f;
    const float top = c.y + std::max(16.0f, (c.height - kFooter - block_height) / 2.0f);
    footer_y_ = std::max(top + block_height + 16.0f, c.y + c.height - kFooter + 6.0f);

    if (wide_) {
        const float phone_width = phone_height * 0.5f;
        front_phone_ = Rectangle{left + 60.0f, top + (block_height - phone_height) / 2.0f + 24.0f,
                                 phone_width, phone_height - 24.0f};
        back_phone_ = Rectangle{left, top + (block_height - phone_height) / 2.0f, phone_width,
                                phone_height - 24.0f};
    }
    const float card_x = wide_ ? left + kPhoneWidth + 60.0f + kGap : left;
    const float card_y = top + (block_height - column_height) / 2.0f;
    main_card_ = Rectangle{card_x, card_y, card_width, kMainCardHeight};
    signup_card_ = Rectangle{card_x, card_y + kMainCardHeight + 12.0f, card_width, kSignupCardHeight};

    const float inner_x = card_x + 36.0f;
    const float inner_width = card_width - 72.0f;
    logo_y_ = card_y + 36.0f;
    float y = card_y + 136.0f;
    username_.set_bounds(Rectangle{inner_x, y, inner_width, kField});
    y += kField + 8.0f;
    password_.set_bounds(Rectangle{inner_x, y, inner_width, kField});
    show_.set_visible(!password_.text().empty());
    show_.set_bounds(Rectangle{inner_x + inner_width - 58.0f, y + 4.0f, 52.0f, kField - 8.0f});
    y += kField + 16.0f;
    login_.set_bounds(Rectangle{inner_x, y, inner_width, 36.0f});
    y += 36.0f + 18.0f;
    or_y_ = y;
    y += 22.0f;
    sample_.set_bounds(Rectangle{inner_x, y, inner_width, 34.0f});

    const std::string lead = adding_ ? "Changed your mind?" : "Don't have an account?";
    const float lead_width = Typography::measure(lead + " ", 15.0f);
    const float action_width = Typography::measure(signup_.label(), 15.0f, true) + 16.0f;
    const float text_x = card_x + (card_width - lead_width - action_width) / 2.0f;
    signup_.set_bounds(Rectangle{text_x + lead_width - 8.0f, signup_card_.y + 13.0f, action_width, 34.0f});
}

void LoginScreen::update(float seconds) {
    clock_ += seconds;
    layout();
    // The Show button sits inside the password box, so it hears the click first.
    show_.update(seconds);
    if (show_.clicked()) {
        const bool hidden = show_.label() == "Show";
        password_.set_password(!hidden);
        show_.set_label(hidden ? "Hide" : "Show");
    }
    username_.update(seconds);
    password_.update(seconds);
    login_.update(seconds);
    sample_.update(seconds);
    signup_.update(seconds);
    if (login_.clicked()) {
        log_in();
    }
    if (sample_.clicked()) {
        choose_sample();
    }
    if (signup_.clicked()) {
        if (adding_) {
            screens_.back();
        } else {
            screens_.open_signup();
        }
    }
}

void LoginScreen::draw_phone(Rectangle phone, bool front) const {
    const Theme& theme = Theme::get();
    const Color bezel{24, 24, 28, 255};
    Paint::panel(Rectangle{phone.x + 6.0f, phone.y + 10.0f, phone.width, phone.height}, Fade(BLACK, 0.12f), 34.0f);
    Paint::panel(phone, bezel, 34.0f);
    const Rectangle screen{phone.x + 10.0f, phone.y + 10.0f, phone.width - 20.0f, phone.height - 20.0f};
    Paint::panel(screen, theme.surface, 26.0f);
    BeginScissorMode(static_cast<int>(screen.x), static_cast<int>(screen.y + 6.0f), static_cast<int>(screen.width),
                     static_cast<int>(screen.height - 12.0f));

    // A tiny copy of the app: top bar, one post, its actions, bottom bar.
    float y = screen.y + 26.0f;
    Icons::draw_logo(Vector2{screen.x + 22.0f, y}, 18.0f, theme.accent, theme.text);
    Typography::draw("FASTagram", screen.x + 36.0f, y - 9.0f, 15.0f, theme.text, true);
    Icons::draw(Icon::Heart, Vector2{screen.x + screen.width - 44.0f, y}, 16.0f, theme.text);
    Icons::draw(Icon::Send, Vector2{screen.x + screen.width - 20.0f, y}, 16.0f, theme.text);
    y += 22.0f;

    const std::size_t count = art_.size();
    if (front) {
        // The pictures change every few seconds, fading through the surface colour.
        const float period = 4.0f;
        const std::size_t index = count == 0 ? 0 : static_cast<std::size_t>(clock_ / period) % count;
        const float phase = std::fmod(clock_, period);
        DrawCircleV(Vector2{screen.x + 22.0f, y + 14.0f}, 11.0f, Paint::tint_for(static_cast<int>(index) + 3));
        Typography::draw(index % 2 == 0 ? "ayesha" : "robotics", screen.x + 40.0f, y + 6.0f, 13.0f, theme.text, true);
        y += 32.0f;
        const Rectangle picture{screen.x, y, screen.width, screen.width * 1.15f};
        if (count > 0) {
            Paint::picture(ctx_.images, art_[index], picture);
            const float fade = phase < 0.4f ? 1.0f - phase / 0.4f : phase > period - 0.4f ? (phase - period + 0.4f) / 0.4f : 0.0f;
            if (fade > 0.0f) {
                DrawRectangleRec(picture, Fade(theme.surface, fade));
            }
        } else {
            Paint::placeholder(picture);
        }
        y += picture.height + 16.0f;
        Icons::draw(Icon::Heart, Vector2{screen.x + 18.0f, y}, 20.0f, theme.like, true);
        Icons::draw(Icon::Comment, Vector2{screen.x + 46.0f, y}, 20.0f, theme.text);
        Icons::draw(Icon::Bookmark, Vector2{screen.x + screen.width - 18.0f, y}, 20.0f, theme.text);
        y += 18.0f;
        Typography::draw(std::to_string(40 + static_cast<int>(index) * 17) + " likes", screen.x + 10.0f, y, 12.0f,
                         theme.text, true);
        const char* const captions[] = {"Fountain break between classes", "Golden hour over the main block",
                                        "Same campus, new semester"};
        Typography::draw(Typography::ellipsize(captions[index % 3], 12.0f, screen.width - 20.0f), screen.x + 10.0f,
                         y + 18.0f, 12.0f, theme.text_muted);
    } else {
        // The phone behind shows a profile grid.
        y += 6.0f;
        const float cell = (screen.width - 4.0f) / 3.0f;
        for (int i = 0; i < 12; ++i) {
            const Rectangle r{screen.x + static_cast<float>(i % 3) * (cell + 2.0f),
                              y + static_cast<float>(i / 3) * (cell + 2.0f), cell, cell};
            if (!grid_.empty()) {
                Paint::picture(ctx_.images, grid_[static_cast<std::size_t>(i) % grid_.size()], r);
            } else {
                Paint::placeholder(r);
            }
        }
    }
    const float bar_y = screen.y + screen.height - 28.0f;
    DrawRectangleRec(Rectangle{screen.x, bar_y - 12.0f, screen.width, 40.0f}, theme.surface);
    const Icon icons[] = {Icon::Home, Icon::Search, Icon::Plus, Icon::Bell, Icon::User};
    for (int i = 0; i < 5; ++i) {
        Icons::draw(icons[i], Vector2{screen.x + screen.width * (static_cast<float>(i) + 0.5f) / 5.0f, bar_y},
                    18.0f, theme.text, i == 0);
    }
    EndScissorMode();
    // The camera notch.
    Paint::panel(Rectangle{phone.x + phone.width / 2.0f - 30.0f, phone.y + 10.0f, 60.0f, 14.0f}, bezel, 7.0f);
}

void LoginScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    DrawRectangleRec(c, theme.background);

    if (wide_) {
        draw_phone(back_phone_, false);
        draw_phone(front_phone_, true);
    }

    // The sign-in card.
    Paint::panel(main_card_, theme.surface, 4.0f);
    Paint::outline(main_card_, theme.border, 4.0f, 1.0f);
    const float center = main_card_.x + main_card_.width / 2.0f;
    const float word = Typography::measure("FASTagram", 34.0f, true);
    Icons::draw_logo(Vector2{center - word / 2.0f - 6.0f, logo_y_ + 22.0f}, 40.0f, theme.accent, theme.text);
    Typography::draw("FASTagram", center - word / 2.0f + 20.0f, logo_y_ + 3.0f, 34.0f, theme.text, true);
    Typography::draw_centered(adding_ ? "Sign in to add another account" : "Campus life, shared.",
                              Rectangle{main_card_.x, logo_y_ + 52.0f, main_card_.width, 20.0f}, 15.0f,
                              theme.text_muted);

    username_.draw();
    password_.draw();
    show_.draw();
    login_.draw();

    const float line_y = or_y_ + 8.0f;
    const float inner_x = main_card_.x + 36.0f;
    const float inner_right = main_card_.x + main_card_.width - 36.0f;
    DrawLineEx(Vector2{inner_x, line_y}, Vector2{center - 22.0f, line_y}, 1.0f, theme.border);
    DrawLineEx(Vector2{center + 22.0f, line_y}, Vector2{inner_right, line_y}, 1.0f, theme.border);
    Typography::draw_centered("OR", Rectangle{center - 20.0f, or_y_, 40.0f, 16.0f}, 13.0f, theme.text_muted, true);
    sample_.draw();

    if (!error_.empty()) {
        Typography::draw_wrapped(error_, inner_x, sample_.bounds().y + 42.0f, inner_right - inner_x, 14.0f,
                                 theme.danger);
    } else {
        Typography::draw_centered(std::string("Sample password: ") + kSamplePassword,
                                  Rectangle{main_card_.x, sample_.bounds().y + 44.0f, main_card_.width, 16.0f},
                                  13.0f, theme.text_muted);
    }

    // The second card: sign up (or cancel when adding an account).
    Paint::panel(signup_card_, theme.surface, 4.0f);
    Paint::outline(signup_card_, theme.border, 4.0f, 1.0f);
    const std::string lead = adding_ ? "Changed your mind?" : "Don't have an account?";
    Typography::draw(lead, signup_.bounds().x - Typography::measure(lead + " ", 15.0f) + 8.0f,
                     signup_.bounds().y + 9.0f, 15.0f, theme.text);
    signup_.draw();

    // Footer.
    Typography::draw_centered("Students  \xC2\xB7  Faculty  \xC2\xB7  Societies  \xC2\xB7  Study groups  \xC2\xB7  "
                              "Campus board  \xC2\xB7  Lost & Found",
                              Rectangle{c.x, footer_y_, c.width, 16.0f}, 12.0f, theme.text_muted);
    Typography::draw_centered("\xC2\xA9 2026 FASTagram  \xC2\xB7  OOP semester project",
                              Rectangle{c.x, footer_y_ + 20.0f, c.width, 16.0f}, 12.0f, theme.text_muted);
}
