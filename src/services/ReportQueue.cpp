#include "services/ReportQueue.h"

#include "core/AppEvent.h"
#include "core/EventBus.h"
#include "core/PermissionError.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/Post.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

#include <algorithm>

ReportQueue::ReportQueue(UserManager& users, PostManager& posts, EventBus& events)
    : users_(users), posts_(posts), events_(events), changed_(false) {}

void ReportQueue::report(int post_id, int reporter_id, Report::Reason reason) {
    const Post* post = posts_.find(post_id);
    if (post == nullptr || !posts_.can_view(*post, reporter_id)) {
        throw ValidationError("That post is not available");
    }
    if (post->author_id() == reporter_id) {
        throw ValidationError("You cannot report your own post");
    }
    if (has_reported(post_id, reporter_id)) {
        throw ValidationError("You have already reported this post");
    }
    reports_.push_back(Report(post_id, reporter_id, reason, Time::now()));
    changed_ = true;

    AppEvent event{EventType::PostReported};
    event.actor_id = reporter_id;
    event.target_user_id = post->author_id();
    event.post_id = post_id;
    event.detail = Report::reason_label(reason);
    events_.publish(event);
}

bool ReportQueue::has_reported(int post_id, int reporter_id) const {
    return std::any_of(reports_.begin(), reports_.end(), [post_id, reporter_id](const Report& r) {
        return r.post_id() == post_id && r.reporter_id() == reporter_id;
    });
}

void ReportQueue::require_admin(int account_id) const {
    const Account* account = users_.find(account_id);
    if (account == nullptr || !account->can_review_reports()) {  // asked of the account (A3)
        throw PermissionError("Only an Admin can review reports");
    }
}

const Report& ReportQueue::require(int report_id) const {
    for (const Report& report : reports_) {
        if (report.id() == report_id) {
            return report;
        }
    }
    throw ValidationError("That report has already been handled");
}

const Array<Report>& ReportQueue::open_reports(int viewer_id) const {
    require_admin(viewer_id);
    return reports_;
}

std::size_t ReportQueue::open_count() const { return reports_.size(); }

template <typename Predicate>
void ReportQueue::remove_if(Predicate predicate) {
    const std::size_t before = reports_.size();
    reports_.erase(std::remove_if(reports_.begin(), reports_.end(), predicate), reports_.end());
    if (reports_.size() != before) {
        changed_ = true;
    }
}

void ReportQueue::dismiss(int report_id, int admin_id) {
    require_admin(admin_id);
    require(report_id);
    remove_if([report_id](const Report& r) { return r.id() == report_id; });
}

void ReportQueue::remove_post(int report_id, int admin_id) {
    require_admin(admin_id);
    const int post_id = require(report_id).post_id();
    posts_.delete_post(post_id, admin_id);  // the Admin may delete any post (P5)
    remove_if([post_id](const Report& r) { return r.post_id() == post_id; });
}

void ReportQueue::on_event(const AppEvent& event) {
    if (event.type == EventType::PostDeleted) {
        const int post_id = event.post_id;
        remove_if([post_id](const Report& r) { return r.post_id() == post_id; });
    } else if (event.type == EventType::AccountDeleted) {
        const int id = event.actor_id;
        remove_if([id](const Report& r) { return r.reporter_id() == id; });
    }
}

bool ReportQueue::is_changed() const { return changed_; }

void ReportQueue::save(const FileManager& files) {
    files.save_reports(reports_);
    changed_ = false;
}

void ReportQueue::load(const FileManager& files) {
    Array<Report> loaded = files.load_reports();
    // Reports of posts that no longer exist are dropped.
    loaded.erase(std::remove_if(loaded.begin(), loaded.end(),
                                [this](const Report& r) { return posts_.find(r.post_id()) == nullptr; }),
                 loaded.end());
    int max_id = 0;
    for (const Report& report : loaded) {
        max_id = std::max(max_id, report.id());
    }
    Report::set_next_id(std::max(Report::peek_next_id(), max_id + 1));
    reports_ = loaded;
    changed_ = false;
}
