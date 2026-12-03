#include "services/ActivityLogger.h"

#include "core/Time.h"
#include "models/Account.h"
#include "services/FileManager.h"
#include "services/UserManager.h"

#include <sstream>

ActivityLogger::ActivityLogger(const FileManager& files, const UserManager& users)
    : files_(files), users_(users), lines_written_(0) {}

void ActivityLogger::on_event(const AppEvent& event) {
    if (event.type == EventType::ThemeChanged || event.type == EventType::UnreadChanged ||
        event.type == EventType::NotificationAdded || event.type == EventType::ChatSeen) {
        return;  // not an important action
    }
    const auto who = [this](int id) {
        const Account* account = users_.find(id);
        return account != nullptr ? "@" + account->username() : "#" + std::to_string(id);
    };

    std::ostringstream line;
    line << Time::now() << " | " << AppEvent::name(event.type);
    if (event.actor_id != 0) {
        line << " | by " << (event.type == EventType::AccountDeleted && !event.detail.empty()
                                 ? "@" + event.detail
                                 : who(event.actor_id));
    }
    if (event.target_user_id != 0) line << " | to " << who(event.target_user_id);
    if (event.post_id != 0) line << " | post " << event.post_id;
    if (event.comment_id != 0) line << " | comment " << event.comment_id;
    if (event.chat_id != 0) line << " | chat " << event.chat_id;
    if (event.group_id != 0) line << " | group " << event.group_id;
    files_.append_log(line.str());
    ++lines_written_;
}

int ActivityLogger::lines_written() const { return lines_written_; }
