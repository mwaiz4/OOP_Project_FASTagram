#pragma once

#include "core/Array.h"
#include "core/EventListener.h"
#include "models/Report.h"

#include <cstddef>

class EventBus;
class FileManager;
class PostManager;
class UserManager;

// The Admin's queue of reported posts (I5, advanced). Anyone who can see a
// post may report it once; only an account that answers yes to
// can_review_reports() (an Admin) may read the queue, dismiss a report or
// remove the post. The queue lives in reports.txt, a text file an Admin can
// also read outside the program. Reports of deleted posts and of deleted
// accounts leave the queue by listening to events.
class ReportQueue : public EventListener {
public:
    ReportQueue(UserManager& users, PostManager& posts, EventBus& events);

    // Throws ValidationError for your own post or a second report of it.
    void report(int post_id, int reporter_id, Report::Reason reason);
    bool has_reported(int post_id, int reporter_id) const;

    // The open reports, oldest first. Throws PermissionError for non-Admins.
    const Array<Report>& open_reports(int viewer_id) const;
    std::size_t open_count() const;
    // Drops a report without acting on it.
    void dismiss(int report_id, int admin_id);
    // Deletes the reported post (undoable for five seconds, like any delete);
    // every report of that post then leaves the queue.
    void remove_post(int report_id, int admin_id);

    void on_event(const AppEvent& event) override;

    bool is_changed() const;
    void save(const FileManager& files);
    void load(const FileManager& files);  // FileError when reports.txt is damaged

private:
    void require_admin(int account_id) const;
    const Report& require(int report_id) const;
    template <typename Predicate>
    void remove_if(Predicate predicate);

    UserManager& users_;
    PostManager& posts_;
    EventBus& events_;
    Array<Report> reports_;  // values, oldest first
    bool changed_;
};
