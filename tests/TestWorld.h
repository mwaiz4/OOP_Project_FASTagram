#pragma once

// A complete set of managers wired to one event bus in the same order as
// Application, so service tests exercise the real integration rules.

#include "core/EventBus.h"
#include "models/FacultyAccount.h"
#include "models/PostDraft.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"
#include "services/ActivityLogger.h"
#include "services/ChatManager.h"
#include "services/FileManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/NotificationManager.h"
#include "services/PostManager.h"
#include "services/SearchEngine.h"
#include "services/UserManager.h"

#include <filesystem>
#include <string>

inline std::string fresh_dir(const std::string& name) {
    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "fastagram_tests" / name;
    std::error_code error;
    std::filesystem::remove_all(dir, error);
    std::filesystem::create_directories(dir);
    return dir.string();
}

struct World {
    explicit World(const std::string& dir)
        : files(dir + "/data"),
          images(dir + "/images"),
          users(bus),
          posts(users, images, bus),
          chats(users, bus),
          notifications(users),
          search(users, posts),
          groups(users, bus),
          logger(files, users) {
        bus.subscribe(&posts);
        bus.subscribe(&chats);
        bus.subscribe(&groups);
        bus.subscribe(&search);
        bus.subscribe(&notifications);
        bus.subscribe(&logger);
    }

    ~World() {
        posts.commit_pending();
        bus.unsubscribe(&logger);
        bus.unsubscribe(&notifications);
        bus.unsubscribe(&search);
        bus.unsubscribe(&groups);
        bus.unsubscribe(&chats);
        bus.unsubscribe(&posts);
    }

    World(const World&) = delete;
    World& operator=(const World&) = delete;

    void save_all() {
        users.save(files);
        posts.save(files);
        chats.save(files);
        notifications.save(files);
        groups.save(files);
        search.save(files);
    }

    void load_all() {
        users.load(files);
        posts.load(files);
        chats.load(files);
        notifications.load(files);
        groups.load(files);
        search.load(files);
    }

    Post* text_post(int author, const std::string& text, int group_id = 0) {
        PostDraft draft;
        draft.type = PostType::Text;
        draft.caption = text;
        draft.group_id = group_id;
        return posts.create_post(draft, author);
    }

    StudentAccount* student(const std::string& username) {
        static int next_roll = 1000;
        return users.sign_up_student(username, "Name " + username, "secret1",
                                     "i26-" + std::to_string(next_roll++));
    }

    EventBus bus;
    FileManager files;
    ImageStore images;
    UserManager users;
    PostManager posts;
    ChatManager chats;
    NotificationManager notifications;
    SearchEngine search;
    GroupManager groups;
    ActivityLogger logger;
};
