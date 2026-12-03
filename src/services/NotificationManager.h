#pragma once

#include "core/EventListener.h"

#include <map>
#include "core/Array.h"

class EventBus;
class FileManager;
class Notification;
class UserManager;

// Listens to the events raised by the other modules and turns them into
// notifications (N1). The unread count lives here and changes only together
// with the list, through the same methods (N2). Whenever a person's count
// changes it announces UnreadChanged, so the bottom bar hears about new
// notifications instead of asking every frame (F6). Saved to notifications.dat.
class NotificationManager : public EventListener {
public:
    NotificationManager(UserManager& users, EventBus& events);
    ~NotificationManager() override;

    NotificationManager(const NotificationManager&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;

    void on_event(const AppEvent& event) override;

    Array<Notification*> for_user(int account_id) const;  // newest first
    int unread_count(int account_id) const;
    void mark_read(int notification_id);
    void mark_all_read(int account_id);
    void clear(int account_id);
    // Announces every current count once, for a listener that just joined.
    void announce_all();

    int revision() const;
    bool is_changed() const;
    void mark_changed();
    void save(const FileManager& files);
    void load(const FileManager& files);

private:
    void add(Notification* notification);
    template <typename Predicate>
    void remove_if(Predicate predicate);
    void recount();
    // Publishes UnreadChanged for every account whose count differs from
    // the last one announced.
    void announce_changes();
    void clear_all();

    UserManager& users_;
    EventBus& events_;
    Array<Notification*> notifications_;  // owned
    std::map<int, int> unread_;                 // account Id -> unread count
    std::map<int, int> announced_;              // the counts listeners last heard
    bool changed_;
    int revision_;
};
