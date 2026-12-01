#pragma once

#include "core/EventListener.h"

#include <map>
#include <vector>

class FileManager;
class Notification;
class UserManager;

// Listens to the events raised by the other modules and turns them into
// notifications (N1). The unread count lives here and changes only together
// with the list, through the same methods (N2). Saved to notifications.dat.
class NotificationManager : public EventListener {
public:
    explicit NotificationManager(UserManager& users);
    ~NotificationManager() override;

    NotificationManager(const NotificationManager&) = delete;
    NotificationManager& operator=(const NotificationManager&) = delete;

    void on_event(const AppEvent& event) override;

    std::vector<Notification*> for_user(int account_id) const;  // newest first
    int unread_count(int account_id) const;
    void mark_read(int notification_id);
    void mark_all_read(int account_id);
    void clear(int account_id);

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
    void clear_all();

    UserManager& users_;
    std::vector<Notification*> notifications_;  // owned
    std::map<int, int> unread_;                 // account Id -> unread count
    bool changed_;
    int revision_;
};
