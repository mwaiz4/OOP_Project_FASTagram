#include "app/Application.h"
#include "core/Array.h"

#include "raylib.h"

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
#include "platform/MediaSource.h"
#include "services/SampleData.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;

Application::Application(const std::string& data_dir)
    : files_(data_dir),
      users_(events_),
      posts_(users_, images_, events_),
      chats_(users_, events_),
      network_(users_, chats_, events_),
      notifications_(users_, events_),
      search_(users_, posts_),
      groups_(users_, events_),
      reports_(users_, posts_, events_),
      logger_(files_, users_),
      ctx_{session_, events_, files_, images_, users_, posts_, chats_, notifications_, search_, groups_, badges_,
           reports_, network_},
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
    // Video posts and the camera: sound through raylib, pictures through
    // Windows Media Foundation. Without them the rest of the app still works.
    InitAudioDevice();
    if (!MediaSource::startup()) {
        std::cerr << "FASTagram: video and camera are not available on this computer\n";
    }
    Typography::load();
    Theme::set_dark(config_.dark_theme);
    dark_seen_ = config_.dark_theme;

    // Listeners hear events in this order; notifications and the log come last.
    events_.subscribe(&posts_);
    events_.subscribe(&chats_);
    events_.subscribe(&network_);
    events_.subscribe(&groups_);
    events_.subscribe(&search_);
    events_.subscribe(&reports_);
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
    screens_->desktop_alerts().set_enabled(config_.desktop_notifications);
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
    events_.unsubscribe(&reports_);
    events_.unsubscribe(&search_);
    events_.unsubscribe(&groups_);
    events_.unsubscribe(&network_);
    events_.unsubscribe(&chats_);
    events_.unsubscribe(&posts_);
    screens_.reset();      // screens release their textures while the window exists
    if (IsAudioDeviceReady()) {
        CloseAudioDevice();  // after the video players closed their streams
    }
    MediaSource::shutdown();
    images_.unload_all();
    Typography::unload();
    CloseWindow();
}

void Application::load_part(const Array<std::string>& names, const std::function<void()>& load) {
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
    load_part({"posts.dat", "comments.dat", "saved.dat"}, [this]() { posts_.load(files_); });
    load_part({"messages.dat"}, [this]() { chats_.load(files_); });
    load_part({"notifications.dat"}, [this]() { notifications_.load(files_); });
    load_part({"groups.dat"}, [this]() { groups_.load(files_); });
    load_part({"reports.txt"}, [this]() { reports_.load(files_); });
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
    if (screens_) {
        config_.desktop_notifications = screens_->desktop_alerts().enabled();
    }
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
    reports_.save(files_);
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
        if (reports_.is_changed()) reports_.save(files_);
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
    network_.update();       // messages between two computers (B2)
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
