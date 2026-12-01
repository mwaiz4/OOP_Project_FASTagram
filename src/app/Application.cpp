#include "app/Application.h"

#include "raylib.h"
#include "rlgl.h"

#include "core/FileError.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Comment.h"
#include "models/FollowRequest.h"
#include "models/Group.h"
#include "models/Message.h"
#include "models/Notification.h"
#include "models/Post.h"
#include "services/SampleData.h"
#include "ui/Layout.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

Application::Application(const std::string& data_dir, const std::string& screenshot_dir)
    : files_(data_dir),
      users_(events_),
      posts_(users_, images_, events_),
      chats_(users_, events_),
      notifications_(users_),
      search_(users_, posts_),
      groups_(users_, events_),
      logger_(files_, users_),
      ctx_{session_, events_, files_, images_, users_, posts_, chats_, notifications_, search_, groups_, badges_},
      screenshot_dir_(screenshot_dir),
      save_timer_(0.0f),
      dark_seen_(false) {
    find_project_root();

    // config.txt is read before anything else (section 5).
    try {
        config_ = files_.load_config();
    } catch (const FileError& error) {
        startup_errors_.push_back(error.what());
    }
    const int width = std::max(kMinWidth, config_.window_width);
    const int height = std::max(kMinHeight, config_.window_height);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(width, height, "FASTagram");
    if (!IsWindowReady()) {
        throw std::runtime_error("Could not open the window");
    }
    SetWindowMinSize(kMinWidth, kMinHeight);
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);  // Esc means "back" in this app
    Typography::load();
    Theme::set_dark(config_.dark_theme);
    dark_seen_ = config_.dark_theme;

    // Listeners hear events in this order; notifications and the log come last.
    events_.subscribe(&posts_);
    events_.subscribe(&chats_);
    events_.subscribe(&groups_);
    events_.subscribe(&search_);
    events_.subscribe(&notifications_);
    events_.subscribe(&logger_);

    SampleData::ensure_pictures(images_);
    set_window_icon();
    load_data();
    apply_next_ids();
    if (SampleData::seed_if_empty(ctx_)) {
        std::cout << "FASTagram: created the sample campus (password for every sample account: "
                  << SampleData::kPassword << ")\n";
    }
    save_all();

    screens_.reset(new ScreenManager(ctx_));
    screens_->start();
    if (!startup_errors_.empty()) {
        // Every startup problem is shown in one place, not as a crash (D3).
        std::string message;
        for (const std::string& error : startup_errors_) {
            message += error + "\n";
            std::cerr << "FASTagram: " << error << '\n';
        }
        screens_->alert("Some data could not be loaded", message +
                        "Damaged files were renamed to *.damaged and the program continued.");
    }
}

Application::~Application() {
    try {
        posts_.commit_pending();  // pending deletes become final
        save_all();
        store_config();
    } catch (const std::exception& error) {
        std::cerr << "FASTagram: could not save on exit: " << error.what() << '\n';
    }
    events_.unsubscribe(&logger_);
    events_.unsubscribe(&notifications_);
    events_.unsubscribe(&search_);
    events_.unsubscribe(&groups_);
    events_.unsubscribe(&chats_);
    events_.unsubscribe(&posts_);
    screens_.reset();      // screens release their textures while the window exists
    images_.unload_all();
    Typography::unload();
    CloseWindow();
}

void Application::load_part(const std::vector<std::string>& names, const std::function<void()>& load) {
    try {
        load();
    } catch (const FileError& error) {
        startup_errors_.push_back(error.what());
        // Keep the damaged files aside so saving does not overwrite them.
        for (const std::string& name : names) {
            files_.quarantine(name);
        }
    }
}

void Application::load_data() {
    load_part({"users.dat", "follows.dat"}, [this]() { users_.load(files_); });
    load_part({"posts.dat", "comments.dat"}, [this]() { posts_.load(files_); });
    load_part({"messages.dat"}, [this]() { chats_.load(files_); });
    load_part({"notifications.dat"}, [this]() { notifications_.load(files_); });
    load_part({"groups.dat"}, [this]() { groups_.load(files_); });
    if (!search_.load(files_)) {
        std::cout << "FASTagram: tags.txt was missing or damaged and has been rebuilt\n";
    }
}

void Application::apply_next_ids() {
    // Ids continue from whichever is larger: config.txt or the loaded records.
    Account::set_next_id(std::max(Account::peek_next_id(), config_.next_id("account")));
    Post::set_next_id(std::max(Post::peek_next_id(), config_.next_id("post")));
    Comment::set_next_id(std::max(Comment::peek_next_id(), config_.next_id("comment")));
    Chat::set_next_id(std::max(Chat::peek_next_id(), config_.next_id("chat")));
    Message::set_next_id(std::max(Message::peek_next_id(), config_.next_id("message")));
    Notification::set_next_id(std::max(Notification::peek_next_id(), config_.next_id("notification")));
    Group::set_next_id(std::max(Group::peek_next_id(), config_.next_id("group")));
    FollowRequest::set_next_id(std::max(FollowRequest::peek_next_id(), config_.next_id("request")));
}

void Application::store_config() {
    config_.dark_theme = Theme::is_dark();
    if (IsWindowReady() && !IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE) && !IsWindowFullscreen()) {
        config_.window_width = GetScreenWidth();
        config_.window_height = GetScreenHeight();
    }
    config_.next_ids["account"] = Account::peek_next_id();
    config_.next_ids["post"] = Post::peek_next_id();
    config_.next_ids["comment"] = Comment::peek_next_id();
    config_.next_ids["chat"] = Chat::peek_next_id();
    config_.next_ids["message"] = Message::peek_next_id();
    config_.next_ids["notification"] = Notification::peek_next_id();
    config_.next_ids["group"] = Group::peek_next_id();
    config_.next_ids["request"] = FollowRequest::peek_next_id();
    files_.save_config(config_);
}

void Application::save_all() {
    users_.save(files_);
    posts_.save(files_);
    chats_.save(files_);
    notifications_.save(files_);
    groups_.save(files_);
    search_.save(files_);
    store_config();
}

void Application::save_changed() {
    // Managers mark records changed; the file layer saves on change (D1).
    try {
        if (users_.is_changed()) users_.save(files_);
        if (posts_.is_changed()) posts_.save(files_);
        if (chats_.is_changed()) chats_.save(files_);
        if (notifications_.is_changed()) notifications_.save(files_);
        if (groups_.is_changed()) groups_.save(files_);
        if (search_.is_changed()) search_.save(files_);
        if (Theme::is_dark() != dark_seen_) {
            dark_seen_ = Theme::is_dark();
            store_config();
        }
    } catch (const FileError& error) {
        screens_->toast(error.what());
    }
}

void Application::frame(float seconds) {
    posts_.update(seconds);  // pending deletes count down
    chats_.update(seconds);  // delivery states and the practice partner
    screens_->update(seconds);
    BeginDrawing();
    screens_->draw();
    EndDrawing();
    save_timer_ += seconds;
    if (save_timer_ >= 0.5f) {
        save_timer_ = 0.0f;
        save_changed();
    }
}

void Application::run() {
    if (!screenshot_dir_.empty()) {
        run_screenshots();
        return;
    }
    while (!WindowShouldClose()) {
        frame(GetFrameTime());
    }
}

void Application::set_window_icon() {
    // The app mark drawn by SampleData (resources/images/app_icon.png).
    Image icon = LoadImage(images_.path_of("app_icon.png").c_str());
    if (icon.data != nullptr) {
        ImageFormat(&icon, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
}

void Application::run_screenshots() {
    std::error_code error;
    fs::create_directories(screenshot_dir_, error);
    int shot = 0;
    const auto capture = [&](const std::string& name) {
        for (int i = 0; i < 40; ++i) {
            frame(1.0f / 60.0f);
        }
        screens_->update(0.0f);
        BeginDrawing();
        screens_->draw();
        rlDrawRenderBatchActive();
        Image image = LoadImageFromScreen();
        EndDrawing();
        char prefix[8];
        std::snprintf(prefix, sizeof(prefix), "%02d_", ++shot);
        const std::string path = (fs::path(screenshot_dir_) / (prefix + name + ".png")).string();
        ExportImage(image, path.c_str());
        UnloadImage(image);
    };
    const auto me = [this]() { return ctx_.my_id(); };
    const auto first_post_of = [this](const std::string& username) {
        const Account* account = users_.find_by_username(username);
        const auto list = account != nullptr ? posts_.posts_by(account->id(), account->id()) : std::vector<Post*>();
        return list.empty() ? 0 : list.front()->id();  // newest
    };

    capture("login");
    screens_->open_signup();
    capture("signup");
    const Account* ayesha = users_.find_by_username("ayesha");
    session_.log_in(ayesha->id());
    screens_->show_main();
    capture("home");
    screens_->go_tab(Tab::Explore);
    capture("explore");
    screens_->go_tab(Tab::NewPost);
    capture("new_post");
    screens_->go_tab(Tab::Home);
    screens_->open_post(first_post_of("ayesha"));
    SetWindowSize(480, 1300);  // tall enough to show the nested comments
    capture("post_and_comments");
    SetWindowSize(480, 820);
    screens_->go_tab(Tab::Profile);
    capture("profile");
    screens_->open_chats();
    capture("chat_list");
    if (Chat* chat = chats_.find_between(me(), users_.find_by_username("hamza.k")->id())) {
        screens_->open_chat(chat->id());
        capture("chat");
    }
    screens_->go_tab(Tab::Notifications);
    capture("notifications");
    screens_->go_tab(Tab::Home);
    screens_->open_campus();
    capture("campus_board");
    screens_->open_settings();
    capture("settings");
    screens_->open_society(users_.find_by_username("robotics")->id());
    capture("society");
    screens_->open_people(me(), PeopleMode::Followers);
    capture("followers");
    screens_->open_groups();
    capture("groups");
    if (!groups_.study_groups_for(me()).empty()) {
        screens_->open_group(groups_.study_groups_for(me()).front()->id());
        capture("study_group");
    }
    screens_->open_tag("campus");
    capture("tag_page");
    screens_->open_edit_profile();
    capture("edit_profile");
    screens_->open_profile(users_.find_by_username("sara")->id());
    capture("private_profile");
    screens_->open_requests();
    capture("follow_requests");
    Theme::set_dark(true);
    screens_->go_tab(Tab::Home);
    capture("home_dark");
    screens_->open_post(first_post_of("hamza.k"));
    capture("dark_post");
    Theme::set_dark(false);
    Layout::toggle_overlay();
    screens_->go_tab(Tab::Home);
    capture("layout_overlay");
    Layout::toggle_overlay();
    SetWindowSize(900, 700);
    capture("wide_window");
}

void Application::find_project_root() {
    std::error_code error;
    const fs::path starts[] = {
        fs::current_path(error),
        fs::path(GetApplicationDirectory()),
    };
    for (fs::path folder : starts) {
        // The folder itself and up to three levels above it, which covers
        // running from the project root or from bin/Debug.
        for (int level = 0; level <= 3 && !folder.empty(); ++level) {
            if (fs::is_directory(folder / "resources", error)) {
                fs::current_path(folder, error);
                if (!error) {
                    return;
                }
            }
            if (folder == folder.parent_path()) {
                break;
            }
            folder = folder.parent_path();
        }
    }
    throw std::runtime_error("Could not find the resources folder");
}
