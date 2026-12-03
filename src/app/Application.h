#pragma once

#include "core/Config.h"
#include "core/EventBus.h"
#include "core/Session.h"
#include "services/ActivityLogger.h"
#include "services/AppContext.h"
#include "services/BadgeCatalog.h"
#include "services/ChatManager.h"
#include "services/FileManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/NetworkLink.h"
#include "services/NotificationManager.h"
#include "services/PostManager.h"
#include "services/ReportQueue.h"
#include "services/SearchEngine.h"
#include "services/UserManager.h"

#include <functional>
#include <memory>
#include <string>
#include "core/Array.h"

class ScreenManager;

// Creates the window, every manager and the first screen, and runs the main
// loop. Members are declared in dependency order, so they are constructed in
// that order and destroyed in reverse. Data is loaded at start, saved when a
// manager reports a change, and saved once more when the program closes.
class Application {
public:
    // data_dir is the folder of the data files ("data" unless --data is given,
    // which lets two copies run side by side to try B2 on one computer).
    explicit Application(const std::string& data_dir = "data");
    ~Application();

    // Exactly one Application owns the window, so it cannot be copied.
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run();

private:
    void load_data();
    void load_part(const Array<std::string>& files, const std::function<void()>& load);
    void apply_next_ids();
    void store_config();
    void save_changed();
    void save_all();
    void frame(float seconds);
    void set_window_icon();

    // Moves the working directory to the folder that holds resources/, so
    // relative paths like "resources/..." and "data/..." always work.
    static void find_project_root();

    static constexpr int kMinWidth = 360;
    static constexpr int kMinHeight = 640;

    Config config_;
    Session session_;
    EventBus events_;
    FileManager files_;
    ImageStore images_;
    UserManager users_;
    PostManager posts_;
    ChatManager chats_;
    NetworkLink network_;
    NotificationManager notifications_;
    SearchEngine search_;
    GroupManager groups_;
    BadgeCatalog badges_;
    ReportQueue reports_;
    ActivityLogger logger_;
    AppContext ctx_;
    std::unique_ptr<ScreenManager> screens_;  // created after the window, destroyed before it closes

    Array<std::string> startup_errors_;
    float save_timer_;
    bool dark_seen_;
};
