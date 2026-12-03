#include "ui/screens/ScreenManager.h"
#include "core/Array.h"

#include "core/AppError.h"
#include "core/EventBus.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Notification.h"
#include "services/AppContext.h"
#include "services/ChatManager.h"
#include "services/NotificationManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Layout.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/actions/BackAction.h"
#include "ui/actions/FullscreenAction.h"
#include "ui/actions/NewPostAction.h"
#include "ui/actions/OverlayAction.h"
#include "ui/screens/AccountSwitcherScreen.h"
#include "ui/screens/CampusBoardScreen.h"
#include "ui/screens/ChatListScreen.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/EditProfileScreen.h"
#include "ui/screens/ExploreScreen.h"
#include "ui/screens/FollowRequestsScreen.h"
#include "ui/screens/GroupScreen.h"
#include "ui/screens/GroupsScreen.h"
#include "ui/screens/HomeScreen.h"
#include "ui/screens/LoginScreen.h"
#include "ui/screens/NewPostScreen.h"
#include "ui/screens/NotificationScreen.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/SettingsScreen.h"
#include "ui/screens/NetworkScreen.h"
#include "ui/screens/ReportsScreen.h"
#include "ui/screens/SignUpScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/TagScreen.h"

#include <algorithm>

ScreenManager::ScreenManager(AppContext& ctx)
    : ctx_(ctx), main_(false), tab_(Tab::Home), navigated_(false),
      back_button_(Icon::Back, "Back (Esc)"), alerts_(ctx, true) {
    tab_buttons_.emplace_back(Icon::Home, "Home");
    tab_buttons_.emplace_back(Icon::Search, "Explore");
    tab_buttons_.emplace_back(Icon::Plus, "New post (Ctrl+N)");
    tab_buttons_.emplace_back(Icon::Bell, "Notifications");
    tab_buttons_.emplace_back(Icon::User, "Profile");

    back_action_ = new BackAction();
    new_post_action_ = new NewPostAction();
    fullscreen_action_ = new FullscreenAction();
    overlay_action_ = new OverlayAction();
    actions_ = {back_action_, new_post_action_, fullscreen_action_, overlay_action_};
    shortcuts_ = {
        Shortcut{KEY_ESCAPE, false, back_action_},
        Shortcut{KEY_N, true, new_post_action_},
        Shortcut{KEY_F11, false, fullscreen_action_},
        Shortcut{KEY_F1, false, overlay_action_},
    };

    // The bell's badge listens for unread counts (F6). It hears every count
    // once now, then only the changes.
    ctx_.events.subscribe(&unread_);
    ctx_.notifications.announce_all();
    ctx_.events.subscribe(&alerts_);
}

ScreenManager::~ScreenManager() {
    ctx_.events.unsubscribe(&alerts_);
    ctx_.events.unsubscribe(&unread_);
    clear_all();
    for (Action* action : actions_) {
        delete action;
    }
}

void ScreenManager::clear_all() {
    for (Screen* screen : stack_) {
        delete screen;
    }
    for (Screen* screen : tabs_) {
        delete screen;
    }
    stack_.clear();
    tabs_.clear();
}

Action& ScreenManager::new_post_action() { return *new_post_action_; }
Action& ScreenManager::fullscreen_action() { return *fullscreen_action_; }
Action& ScreenManager::overlay_action() { return *overlay_action_; }

// ----- Stack -----

Screen* ScreenManager::top() const {
    if (!stack_.empty()) {
        return stack_.back();
    }
    if (main_ && !tabs_.empty()) {
        return tabs_[static_cast<std::size_t>(tab_)];
    }
    return nullptr;
}

bool ScreenManager::in_main() const { return main_; }
Tab ScreenManager::tab() const { return tab_; }

bool ScreenManager::can_go_back() const {
    // Outside the main window the bottom screen is the login screen.
    return main_ ? !stack_.empty() : stack_.size() > 1;
}

void ScreenManager::later(std::function<void()> change) {
    pending_.push_back(std::move(change));
}

void ScreenManager::start() {
    if (ctx_.session.is_logged_in() && ctx_.me() != nullptr) {
        show_main();
    } else {
        show_login();
    }
    apply_pending();
}

void ScreenManager::push(Screen* screen) {
    later([this, screen]() {
        stack_.push_back(screen);
        navigated_ = true;
    });
}

void ScreenManager::back() {
    if (modal_.is_open()) {
        modal_.close();
        return;
    }
    later([this]() {
        if (can_go_back()) {
            delete stack_.back();
            stack_.pop_back();
            navigated_ = true;
        }
    });
}

void ScreenManager::go_tab(Tab tab) {
    later([this, tab]() {
        if (!main_) {
            return;
        }
        for (Screen* screen : stack_) {
            delete screen;
        }
        stack_.clear();
        tab_ = tab;
        navigated_ = true;
    });
}

void ScreenManager::show_login(bool adding_account) {
    later([this, adding_account]() {
        if (adding_account && main_) {
            stack_.push_back(new LoginScreen(ctx_, *this, true));
        } else {
            clear_all();
            main_ = false;
            stack_.push_back(new LoginScreen(ctx_, *this, false));
        }
        navigated_ = true;
    });
}

void ScreenManager::show_main() {
    later([this]() {
        clear_all();
        main_ = true;
        tab_ = Tab::Home;
        // The five tab screens are created together and stay alive together.
        tabs_.push_back(new HomeScreen(ctx_, *this));
        tabs_.push_back(new ExploreScreen(ctx_, *this));
        tabs_.push_back(new NewPostScreen(ctx_, *this));
        tabs_.push_back(new NotificationScreen(ctx_, *this));
        tabs_.push_back(new ProfileScreen(ctx_, *this, 0, true));
        navigated_ = true;
    });
}

void ScreenManager::log_out() {
    AppEvent event(EventType::LoggedOut);
    event.actor_id = ctx_.my_id();
    ctx_.events.publish(event);
    ctx_.session.log_out();
    if (ctx_.session.is_logged_in()) {
        show_main();  // another signed-in account takes over (A7)
        toast("Switched to @" + ctx_.me()->username());
    } else {
        show_login();
    }
}

void ScreenManager::switch_account(int account_id) {
    if (ctx_.session.switch_to(account_id)) {
        show_main();
        if (const Account* me = ctx_.me()) {
            toast("Now using @" + me->username());
        }
    }
}

void ScreenManager::apply_pending() {
    Screen* before = top();
    // Apply one change at a time; a change may queue further changes.
    while (!pending_.empty()) {
        Array<std::function<void()>> changes;
        changes.swap(pending_);
        for (auto& change : changes) {
            change();
        }
    }
    if (navigated_) {
        navigated_ = false;
        // The screen that was showing hears it is hidden, if it still exists
        // (a screen that was closed has already been deleted).
        const bool alive = std::find(tabs_.begin(), tabs_.end(), before) != tabs_.end() ||
                           std::find(stack_.begin(), stack_.end(), before) != stack_.end();
        if (before != nullptr && before != top() && alive) {
            before->on_hide();
        }
        if (Screen* screen = top()) {
            screen->on_show();
            // Lay the new screen out before it is first drawn, without input.
            const bool was_blocked = Input::blocked();
            Input::set_blocked(true);
            screen->update(0.0f);
            Input::set_blocked(was_blocked);
        }
    }
}

// ----- Navigation helpers -----

void ScreenManager::open_post(int post_id) { push(new PostDetailScreen(ctx_, *this, post_id)); }

void ScreenManager::open_profile(int account_id) {
    const Account* account = ctx_.users.find(account_id);
    if (account == nullptr) {
        toast("That account no longer exists");
        return;
    }
    if (account_id == ctx_.my_id() && main_) {
        go_tab(Tab::Profile);
    } else if (account->has_society_page()) {
        open_society(account_id);  // a society name opens the society page
    } else {
        push(new ProfileScreen(ctx_, *this, account_id, false));
    }
}

void ScreenManager::open_profile_by_username(const std::string& username) {
    const Account* account = ctx_.users.find_by_username(username);
    if (account == nullptr) {
        toast("No account called @" + username);
        return;
    }
    open_profile(account->id());
}

void ScreenManager::open_tag(const std::string& tag) { push(new TagScreen(ctx_, *this, tag)); }
void ScreenManager::open_chats() { push(new ChatListScreen(ctx_, *this)); }
void ScreenManager::open_chat(int chat_id) { push(new ChatScreen(ctx_, *this, chat_id)); }

void ScreenManager::open_chat_with(int account_id) {
    Chat* chat = nullptr;
    if (attempt([&]() { chat = ctx_.chats.open_with(ctx_.my_id(), account_id); }) && chat != nullptr) {
        open_chat(chat->id());
    }
}

void ScreenManager::open_campus() { push(new CampusBoardScreen(ctx_, *this)); }
void ScreenManager::open_settings() { push(new SettingsScreen(ctx_, *this)); }
void ScreenManager::open_people(int id, PeopleMode mode) { push(new PeopleListScreen(ctx_, *this, id, mode)); }
void ScreenManager::open_edit_profile() { push(new EditProfileScreen(ctx_, *this)); }
void ScreenManager::follow_link(const TextParser::Token& token) {
    switch (token.kind) {
    case TextParser::Token::Kind::Hashtag:
        open_tag(token.value);
        break;
    case TextParser::Token::Kind::Mention:
        open_profile_by_username(token.value);
        break;
    case TextParser::Token::Kind::Link: {
        const std::string url = token.value;
        confirm("Open this link?", url, "Open", false, [url]() { OpenURL(url.c_str()); });
        break;
    }
    case TextParser::Token::Kind::Text:
        break;
    }
}

void ScreenManager::open_requests() { push(new FollowRequestsScreen(ctx_, *this)); }
void ScreenManager::open_reports() { push(new ReportsScreen(ctx_, *this)); }
void ScreenManager::open_network() { push(new NetworkScreen(ctx_, *this)); }
DesktopAlerts& ScreenManager::desktop_alerts() { return alerts_; }
void ScreenManager::open_groups() { push(new GroupsScreen(ctx_, *this)); }
void ScreenManager::open_group(int group_id) { push(new GroupScreen(ctx_, *this, group_id)); }
void ScreenManager::open_society(int account_id) { push(new SocietyScreen(ctx_, *this, account_id)); }
void ScreenManager::open_signup() { push(new SignUpScreen(ctx_, *this)); }
void ScreenManager::open_switcher() { push(new AccountSwitcherScreen(ctx_, *this)); }

void ScreenManager::open_new_post(PostType kind) {
    go_tab(Tab::NewPost);
    later([this, kind]() {
        if (main_ && !tabs_.empty()) {
            static_cast<NewPostScreen*>(tabs_[static_cast<std::size_t>(Tab::NewPost)])->select_kind(kind);
        }
    });
}

void ScreenManager::open_target(const NotificationTarget& target) {
    switch (target.kind) {
    case NotificationTarget::Kind::Post: open_post(target.id); break;
    case NotificationTarget::Kind::Profile: open_profile(target.id); break;
    case NotificationTarget::Kind::Chat: open_chat(target.id); break;
    case NotificationTarget::Kind::FollowRequests: open_requests(); break;
    case NotificationTarget::Kind::CampusBoard: open_campus(); break;
    case NotificationTarget::Kind::None: break;
    }
}

// ----- Feedback -----

void ScreenManager::toast(const std::string& message) { toast_.show(message); }

void ScreenManager::toast_with_undo(const std::string& message, std::function<void()> undo) {
    toast_.show_with_action(message, "Undo", std::move(undo), 5.0f);
}

void ScreenManager::confirm(const std::string& title, const std::string& message,
                            const std::string& yes_label, bool danger, std::function<void()> on_yes) {
    modal_.confirm(title, message, yes_label, danger, std::move(on_yes));
}

void ScreenManager::prompt(const std::string& title, const std::string& initial, std::size_t max_length,
                           std::function<void(const std::string&)> on_submit) {
    modal_.prompt(title, initial, max_length, std::move(on_submit));
}

void ScreenManager::alert(const std::string& title, const std::string& message) {
    modal_.alert(title, message);
}

void ScreenManager::choices(const std::string& title,
                            const Array<std::pair<std::string, std::function<void()>>>& options) {
    modal_.choices(title, options);
}

bool ScreenManager::attempt(const std::function<void()>& action) {
    try {
        action();
        return true;
    } catch (const AppError& error) {
        toast(error.what());  // every expected error is shown the same way
    } catch (const std::exception& error) {
        toast(std::string("Something went wrong: ") + error.what());
    }
    return false;
}

// ----- Frame -----

void ScreenManager::handle_shortcuts() {
    const bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    for (const Shortcut& shortcut : shortcuts_) {
        if (IsKeyPressed(shortcut.key) && shortcut.ctrl == ctrl) {
            shortcut.action->run(*this);
        }
    }
}

VideoPlayer& ScreenManager::video() { return video_; }

bool ScreenManager::full_window() const {
    const Screen* screen = top();
    return screen != nullptr && screen->full_window();
}

void ScreenManager::update_bars(float seconds) {
    if (full_window()) {
        back_button_.set_visible(false);
        return;
    }
    back_button_.set_visible(can_go_back());
    back_button_.set_bounds(Rectangle{Layout::top_bar().x + 6.0f, Layout::top_bar().y + 8.0f, 40.0f, 40.0f});
    back_button_.update(seconds);
    if (back_button_.clicked()) {
        back_action_->run(*this);
    }
    if (Screen* screen = top()) {
        screen->update_top_bar(Layout::top_bar(), seconds);
    }

    if (!main_ || top() == nullptr || !top()->shows_bottom_bar()) {
        return;
    }
    const Rectangle bar = Layout::bottom_bar();
    const float slot = bar.width / 5.0f;
    for (std::size_t i = 0; i < tab_buttons_.size(); ++i) {
        IconButton& button = tab_buttons_[i];
        button.set_bounds(Rectangle{bar.x + slot * static_cast<float>(i) + (slot - 48.0f) / 2.0f, bar.y + 6.0f,
                                    48.0f, 48.0f});
        const bool active = stack_.empty() && static_cast<std::size_t>(tab_) == i;
        button.set_filled(active);
        if (i == static_cast<std::size_t>(Tab::Notifications)) {
            button.set_badge(unread_.count_for(ctx_.my_id()));
        }
        button.update(seconds);
        if (button.clicked()) {
            if (i == static_cast<std::size_t>(Tab::NewPost)) {
                new_post_action_->run(*this);  // the same action as Ctrl+N
            } else {
                go_tab(static_cast<Tab>(i));
            }
        }
    }
}

void ScreenManager::update(float seconds) {
    Layout::update();
    Input::begin_frame(seconds);

    handle_shortcuts();
    modal_.update(seconds);
    if (modal_.is_open()) {
        Input::set_blocked(true);  // nothing behind a dialog reacts
    }
    toast_.update(seconds);
    update_bars(seconds);

    if (Screen* screen = top()) {
        Input::push_clip(screen->full_window() ? Layout::window()
                                               : Layout::content(main_ && screen->shows_bottom_bar()));
        screen->update(seconds);
        Input::pop_clip();
    }
    video_.update(seconds);
    Input::set_blocked(false);
    apply_pending();
    Input::end_frame();
}

void ScreenManager::draw_top_bar() const {
    const Theme& theme = Theme::get();
    const Rectangle bar = Layout::top_bar();
    DrawRectangleRec(bar, theme.surface);
    Paint::divider(bar.x, bar.x + bar.width, bar.y + bar.height - 1.0f);
    back_button_.draw();
    const Screen* screen = top();
    const std::string title = screen != nullptr ? screen->title() : "";
    const float left = bar.x + (can_go_back() ? 52.0f : 16.0f);
    if (title.empty()) {
        Icons::draw_logo(Vector2{left + 14.0f, bar.y + bar.height / 2.0f}, 28.0f, theme.accent, theme.text);
        Typography::draw("FASTagram", left + 36.0f, bar.y + 16.0f, 22.0f, theme.text, true);
    } else {
        Typography::draw(Typography::ellipsize(title, 19.0f, bar.width - 180.0f, true), left, bar.y + 17.0f,
                         19.0f, theme.text, true);
    }
    if (screen != nullptr) {
        screen->draw_top_bar(bar);
    }
}

void ScreenManager::draw_bottom_bar() const {
    const Theme& theme = Theme::get();
    const Rectangle bar = Layout::bottom_bar();
    DrawRectangleRec(bar, theme.surface);
    Paint::divider(bar.x, bar.x + bar.width, bar.y);
    for (const IconButton& button : tab_buttons_) {
        button.draw();
    }
}

void ScreenManager::draw_tooltip() const {
    const std::string& text = Input::tooltip();
    if (text.empty()) {
        return;
    }
    const Theme& theme = Theme::get();
    const Vector2 at = Input::tooltip_position();
    const float width = Typography::measure(text, 13.0f) + 16.0f;
    const Rectangle column = Layout::column();
    float x = at.x - width / 2.0f;
    x = std::max(column.x + 4.0f, std::min(x, column.x + column.width - width - 4.0f));
    const float y = at.y < column.y + 60.0f ? at.y + 52.0f : at.y - 30.0f;
    const Rectangle box{x, y, width, 24.0f};
    Paint::panel(box, theme.text, 6.0f);
    Typography::draw_centered(text, box, 13.0f, theme.surface);
}

void ScreenManager::draw_overlay() const {
    if (!Layout::overlay()) {
        return;
    }
    const Color pink{255, 0, 170, 255};
    for (const Rectangle& r : Input::widget_bounds()) {
        DrawRectangleLinesEx(r, 1.0f, Fade(pink, 0.8f));
    }
    const Screen* screen = top();
    DrawRectangleLinesEx(Layout::column(), 2.0f, SKYBLUE);
    DrawRectangleLinesEx(Layout::top_bar(), 2.0f, ORANGE);
    DrawRectangleLinesEx(Layout::content(main_ && screen != nullptr && screen->shows_bottom_bar()), 2.0f, LIME);
    if (main_) {
        DrawRectangleLinesEx(Layout::bottom_bar(), 2.0f, ORANGE);
    }
    const std::string info = "F1 layout overlay  |  window " + std::to_string(GetScreenWidth()) + "x" +
                             std::to_string(GetScreenHeight()) + "  |  " +
                             std::to_string(Input::widget_bounds().size()) + " widgets";
    DrawRectangle(0, 0, static_cast<int>(Typography::measure(info, 14.0f) + 16.0f), 24, Fade(BLACK, 0.7f));
    Typography::draw(info, 8.0f, 4.0f, 14.0f, WHITE);
}

void ScreenManager::draw() const {
    const Theme& theme = Theme::get();
    ClearBackground(theme.background);
    if (full_window()) {
        top()->draw();  // a full-window screen (login) draws its own frame
    } else {
        DrawRectangleRec(Layout::column(), theme.surface);
        if (const Screen* screen = top()) {
            screen->draw();
        }
        draw_top_bar();
        if (main_ && top() != nullptr && top()->shows_bottom_bar()) {
            draw_bottom_bar();
        }
    }
    toast_.draw();
    modal_.draw();
    draw_tooltip();
    draw_overlay();
}
