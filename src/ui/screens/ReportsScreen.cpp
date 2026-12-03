#include "ui/screens/ReportsScreen.h"

#include "core/TextParser.h"
#include "core/AppError.h"
#include "core/Theme.h"
#include "models/Post.h"
#include "models/Report.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "services/ReportQueue.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

ReportsScreen::ReportsScreen(AppContext& ctx, ScreenManager& screens) : Screen(ctx, screens), allowed_(false) {}

std::string ReportsScreen::title() const { return "Reported posts"; }

void ReportsScreen::update(float seconds) {
    const Rectangle c = content();
    rows_.clear();
    const Array<Report>* reports = nullptr;
    try {
        reports = &ctx_.reports.open_reports(ctx_.my_id());
        allowed_ = true;
    } catch (const AppError&) {
        allowed_ = false;  // not an Admin: the queue said no
        return;
    }

    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    float y = scroll_.content_top() + 8.0f;
    for (const Report& report : *reports) {
        Row row{report.id(), report.post_id(), Rectangle{c.x, y, c.width, 110.0f}, {}, {}, {}};
        const float button_y = y + 68.0f;
        row.view = Rectangle{c.x + 16.0f, button_y, 80.0f, 32.0f};
        row.remove = Rectangle{c.x + 104.0f, button_y, 120.0f, 32.0f};
        row.dismiss = Rectangle{c.x + 232.0f, button_y, 90.0f, 32.0f};
        rows_.push_back(row);
        y += 118.0f;
    }
    // Act after the rows are built: handling a report changes the queue.
    for (const Row& row : rows_) {
        for (const Rectangle& r : {row.view, row.remove, row.dismiss}) {
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        const int id = row.report_id;
        if (Input::clicked(row.view)) {
            screens_.open_post(row.post_id);
            break;
        }
        if (Input::clicked(row.dismiss)) {
            if (screens_.attempt([&]() { ctx_.reports.dismiss(id, ctx_.my_id()); })) {
                screens_.toast("Report dismissed");
            }
            break;
        }
        if (Input::clicked(row.remove)) {
            ScreenManager* screens = &screens_;
            AppContext* ctx = &ctx_;
            screens_.confirm("Remove this post?", "Every report of it is closed. You can undo for five seconds.",
                             "Remove", true, [screens, ctx, id]() {
                                 if (screens->attempt([&]() { ctx->reports.remove_post(id, ctx->my_id()); })) {
                                     screens->toast_with_undo("Post removed", [ctx]() { ctx->posts.undo_delete(); });
                                 }
                             });
            break;
        }
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 16.0f);
}

void ReportsScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    if (!allowed_) {
        Typography::draw_centered("Only an Admin can review reports", Rectangle{c.x, c.y + 40.0f, c.width, 20.0f}, 15.0f,
                                  theme.text_muted);
        return;
    }
    scroll_.begin_draw();
    for (const Row& row : rows_) {
        Paint::panel(Rectangle{row.area.x + 8.0f, row.area.y, row.area.width - 16.0f, row.area.height}, theme.surface_alt,
                     12.0f);
        const Post* post = ctx_.posts.find(row.post_id);
        std::string reason;
        std::string reporter;
        std::string when;
        try {
            for (const Report& report : ctx_.reports.open_reports(ctx_.my_id())) {
                if (report.id() == row.report_id) {
                    reason = Report::reason_label(report.reason());
                    reporter = ctx_.users.name_of(report.reporter_id());
                    when = report.created().label();
                }
            }
        } catch (const AppError&) {
        }
        const std::string what = post != nullptr
                                     ? post->kind_label() + " by " + ctx_.users.name_of(post->author_id())
                                     : "A post that is being deleted";
        Typography::draw(Typography::ellipsize(what, 15.0f, row.area.width - 48.0f, true), row.area.x + 20.0f,
                         row.area.y + 10.0f, 15.0f, theme.text, true);
        Typography::draw(reason + "  ·  reported by " + reporter + "  ·  " + when, row.area.x + 20.0f,
                         row.area.y + 32.0f, 12.0f, theme.text_muted);
        if (post != nullptr) {
            Typography::draw(Typography::ellipsize(TextParser::plain(post->caption()), 13.0f, row.area.width - 48.0f), row.area.x + 20.0f,
                             row.area.y + 48.0f, 13.0f, theme.text);
        }
        Paint::panel(row.view, theme.surface, 16.0f);
        Typography::draw_centered("View", row.view, 13.0f, theme.text, true);
        Paint::panel(row.remove, theme.danger, 16.0f);
        Typography::draw_centered("Remove post", row.remove, 13.0f, theme.accent_text, true);
        Paint::panel(row.dismiss, theme.surface, 16.0f);
        Typography::draw_centered("Dismiss", row.dismiss, 13.0f, theme.text, true);
    }
    if (rows_.empty()) {
        Typography::draw_centered("No open reports", Rectangle{c.x, scroll_.content_top() + 40.0f, c.width, 20.0f}, 15.0f,
                                  theme.text_muted);
        Typography::draw_centered("The queue is also kept in data/reports.txt.",
                                  Rectangle{c.x, scroll_.content_top() + 64.0f, c.width, 18.0f}, 13.0f, theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
