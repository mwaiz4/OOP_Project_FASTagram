#include "services/NotificationManager.h"

#include "core/BinaryIO.h"
#include "models/Account.h"
#include "models/CommentNotification.h"
#include "models/FollowAcceptedNotification.h"
#include "models/FollowNotification.h"
#include "models/FollowRequestNotification.h"
#include "models/LikeNotification.h"
#include "models/NoticeNotification.h"
#include "models/NotificationFactory.h"
#include "services/FileManager.h"
#include "services/UserManager.h"

#include <algorithm>
#include <istream>
#include <ostream>

NotificationManager::NotificationManager(UserManager& users)
    : users_(users), changed_(false), revision_(0) {}

NotificationManager::~NotificationManager() {
    clear_all();
}

void NotificationManager::clear_all() {
    for (Notification* notification : notifications_) {
        delete notification;
    }
    notifications_.clear();
    unread_.clear();
}

void NotificationManager::add(Notification* notification) {
    const int recipient = notification->recipient_id();
    const int actor = notification->actor_id();
    // Nobody is notified about themselves or about someone hidden from them.
    if (recipient == actor || users_.find(recipient) == nullptr || users_.are_hidden(recipient, actor)) {
        delete notification;
        return;
    }
    notifications_.push_back(notification);
    ++unread_[recipient];  // list and count change together
    mark_changed();
}

template <typename Predicate>
void NotificationManager::remove_if(Predicate predicate) {
    bool removed = false;
    for (auto it = notifications_.begin(); it != notifications_.end();) {
        if (predicate(**it)) {
            if (!(*it)->is_read()) {
                --unread_[(*it)->recipient_id()];
            }
            delete *it;
            it = notifications_.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (removed) {
        mark_changed();
    }
}

void NotificationManager::on_event(const AppEvent& event) {
    const Time now = Time::now();
    switch (event.type) {
    case EventType::PostLiked:
        add(new LikeNotification(event.target_user_id, event.actor_id, now, event.post_id));
        break;
    case EventType::CommentAdded:
        add(new CommentNotification(event.target_user_id, event.actor_id, now, event.post_id,
                                    event.detail, false));
        break;
    case EventType::ReplyAdded:
        add(new CommentNotification(event.target_user_id, event.actor_id, now, event.post_id,
                                    event.detail, true));
        break;
    case EventType::Followed:
        add(new FollowNotification(event.target_user_id, event.actor_id, now));
        break;
    case EventType::FollowRequested:
        add(new FollowRequestNotification(event.target_user_id, event.actor_id, now));
        break;
    case EventType::FollowAccepted:
        add(new FollowAcceptedNotification(event.target_user_id, event.actor_id, now));
        break;
    case EventType::NoticePublished:
        // A notice reaches every account (X2).
        for (const Account* account : users_.all()) {
            if (account->id() != event.actor_id) {
                add(new NoticeNotification(account->id(), event.actor_id, now, event.post_id,
                                           event.detail));
            }
        }
        break;
    case EventType::PostDeleted: {
        const int post_id = event.post_id;
        remove_if([post_id](const Notification& n) { return n.post_id() == post_id; });
        break;
    }
    case EventType::AccountDeleted: {
        const int id = event.actor_id;
        remove_if([id](const Notification& n) { return n.recipient_id() == id || n.actor_id() == id; });
        unread_.erase(id);
        break;
    }
    case EventType::Blocked: {
        const int a = event.actor_id;
        const int b = event.target_user_id;
        remove_if([a, b](const Notification& n) {
            return (n.recipient_id() == a && n.actor_id() == b) ||
                   (n.recipient_id() == b && n.actor_id() == a);
        });
        break;
    }
    default:
        break;
    }
}

std::vector<Notification*> NotificationManager::for_user(int account_id) const {
    std::vector<Notification*> result;
    for (Notification* notification : notifications_) {
        if (notification->recipient_id() == account_id &&
            !users_.are_hidden(account_id, notification->actor_id())) {
            result.push_back(notification);
        }
    }
    std::sort(result.begin(), result.end(), [](const Notification* a, const Notification* b) {
        if (a->created() != b->created()) {
            return b->created() < a->created();
        }
        return a->id() > b->id();
    });
    return result;
}

int NotificationManager::unread_count(int account_id) const {
    const auto found = unread_.find(account_id);
    return found == unread_.end() ? 0 : found->second;
}

void NotificationManager::mark_read(int notification_id) {
    for (Notification* notification : notifications_) {
        if (notification->id() == notification_id && notification->mark_read()) {
            --unread_[notification->recipient_id()];
            mark_changed();
        }
    }
}

void NotificationManager::mark_all_read(int account_id) {
    for (Notification* notification : notifications_) {
        if (notification->recipient_id() == account_id) {
            notification->mark_read();
        }
    }
    unread_[account_id] = 0;
    mark_changed();
}

void NotificationManager::clear(int account_id) {
    remove_if([account_id](const Notification& n) { return n.recipient_id() == account_id; });
    unread_[account_id] = 0;
}

void NotificationManager::recount() {
    unread_.clear();
    for (const Notification* notification : notifications_) {
        if (!notification->is_read()) {
            ++unread_[notification->recipient_id()];
        }
    }
}

int NotificationManager::revision() const { return revision_; }
bool NotificationManager::is_changed() const { return changed_; }

void NotificationManager::mark_changed() {
    changed_ = true;
    ++revision_;
}

void NotificationManager::save(const FileManager& files) {
    files.save_binary("notifications.dat", [this](std::ostream& out) {
        BinaryIO::write_header(out, static_cast<std::uint32_t>(notifications_.size()));
        for (const Notification* notification : notifications_) {
            BinaryIO::write_record(out, static_cast<std::uint8_t>(notification->kind()), *notification);
        }
    });
    changed_ = false;
}

void NotificationManager::load(const FileManager& files) {
    std::vector<Notification*> loaded;
    try {
        files.load_binary("notifications.dat", [&loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::string bytes;
                Notification* notification = NotificationFactory::create(BinaryIO::read_record(in, bytes));
                loaded.push_back(notification);
                BinaryIO::read_into(bytes, *notification);
            }
        });
    } catch (...) {
        for (Notification* notification : loaded) {
            delete notification;
        }
        throw;
    }
    clear_all();
    notifications_ = loaded;
    int max_id = 0;
    for (const Notification* notification : notifications_) {
        max_id = std::max(max_id, notification->id());
    }
    Notification::set_next_id(std::max(Notification::peek_next_id(), max_id + 1));
    recount();
    changed_ = false;
    ++revision_;
}
