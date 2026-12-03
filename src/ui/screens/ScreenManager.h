#pragma once

#include "core/TextParser.h"

#include "models/Post.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/DesktopAlerts.h"
#include "ui/VideoPlayer.h"
#include "ui/views/UnreadBadge.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/Modal.h"
#include "ui/widgets/Toast.h"

#include <functional>
#include <string>
#include <utility>
#include "core/Array.h"

class Action;
class Screen;
struct AppContext;
struct NotificationTarget;

enum class Tab { Home = 0, Explore = 1, NewPost = 2, Notifications = 3, Profile = 4 };

// Owns every screen (F3). The five tab screens stay alive together; every
// other screen is new-ed, pushed on a stack above them, and deleted when it
// is popped. Changes to the stack requested during an update are applied
// after the update finishes, so a screen is never deleted while it runs.
//
// It also owns the single Modal and Toast of the program (T4) and the
// keyboard shortcuts, which are bound to Action objects (T3).
class ScreenManager {
public:
    explicit ScreenManager(AppContext& ctx);
    ~ScreenManager();

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    void start();  // the login screen, or the main window if already signed in
    void update(float seconds);
    void draw() const;

    // ----- Navigation (applied after the current update) -----
    void push(Screen* screen);  // takes ownership
    void back();
    void go_tab(Tab tab);
    Tab tab() const;
    bool in_main() const;
    void show_login(bool adding_account = false);
    void show_main();
    void log_out();
    void switch_account(int account_id);

    void open_post(int post_id);
    void open_profile(int account_id);
    void open_profile_by_username(const std::string& username);
    void open_tag(const std::string& tag);
    // Follows a clicked link of rich text (P6, B8): a tag page, a profile or,
    // after asking, the web browser. Every LinkText hands its clicks here.
    void follow_link(const TextParser::Token& token);
    void open_chats();
    void open_chat(int chat_id);
    void open_chat_with(int account_id);
    void open_campus();
    void open_settings();
    void open_people(int id, PeopleMode mode);
    void open_edit_profile();
    void open_requests();
    void open_reports();
    void open_network();
    DesktopAlerts& desktop_alerts();
    void open_groups();
    void open_group(int group_id);
    void open_society(int account_id);
    void open_signup();
    void open_switcher();
    void open_new_post(PostType kind);
    void open_target(const NotificationTarget& target);

    // ----- Feedback -----
    void toast(const std::string& message);
    void toast_with_undo(const std::string& message, std::function<void()> undo);
    void confirm(const std::string& title, const std::string& message, const std::string& yes_label,
                 bool danger, std::function<void()> on_yes);
    void prompt(const std::string& title, const std::string& initial, std::size_t max_length,
                std::function<void(const std::string&)> on_submit);
    void alert(const std::string& title, const std::string& message);
    void choices(const std::string& title,
                 const Array<std::pair<std::string, std::function<void()>>>& options);
    // Runs an action; an AppError becomes a toast. Returns true on success.
    bool attempt(const std::function<void()>& action);

    // The one player for video posts, so only one video plays at a time.
    VideoPlayer& video();

    Action& new_post_action();
    Action& fullscreen_action();
    Action& overlay_action();

private:
    struct Shortcut {
        int key;
        bool ctrl;
        Action* action;
    };

    Screen* top() const;
    bool can_go_back() const;
    void later(std::function<void()> change);
    void apply_pending();
    void clear_all();
    void handle_shortcuts();
    void update_bars(float seconds);
    void draw_top_bar() const;
    void draw_bottom_bar() const;
    void draw_overlay() const;
    void draw_tooltip() const;
    bool full_window() const;  // the top screen draws the whole window itself

    AppContext& ctx_;
    Array<Screen*> tabs_;   // owned: the five tab screens
    Array<Screen*> stack_;  // owned: detail screens above them
    bool main_;
    Tab tab_;
    Array<std::function<void()>> pending_;
    bool navigated_;

    Modal modal_;
    Toast toast_;
    IconButton back_button_;
    Array<IconButton> tab_buttons_;
    UnreadBadge unread_;  // hears UnreadChanged; subscribed for the manager's lifetime (F6)
    DesktopAlerts alerts_;  // operating-system notifications; subscribed likewise (B9)
    VideoPlayer video_;     // shared by every video card

    Array<Action*> actions_;  // owned
    Array<Shortcut> shortcuts_;
    Action* back_action_;
    Action* new_post_action_;
    Action* fullscreen_action_;
    Action* overlay_action_;
};
