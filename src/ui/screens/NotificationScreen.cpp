#include "ui/screens/NotificationScreen.h"

#include "core/Theme.h"
#include "models/Notification.h"
#include "services/AppContext.h"
#include "services/NotificationManager.h"
#include "services/UserManager.h"
#include "ui/Icons.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

namespace {

// Each kind of notification has its own icon and colour.
void draw_kind_icon(NotificationKind kind, Vector2 center) {
    const Theme& theme = Theme::get();
    Icon icon = Icon::Bell;
    Color color = theme.accent;
    bool filled = false;
    switch (kind) {
    case NotificationKind::Like: icon = Icon::Heart; color = theme.like; filled = true; break;
    case NotificationKind::Comment: icon = Icon::Comment; color = theme.accent; break;
    case NotificationKind::Follow: icon = Icon::User; color = theme.success; filled = true; break;
    case NotificationKind::FollowRequest: icon = Icon::Lock; color = theme.warning; break;
    case NotificationKind::FollowAccepted: icon = Icon::Check; color = theme.success; break;
    case NotificationKind::Notice: icon = Icon::Megaphone; color = theme.warning; break;
    }
    DrawCircleV(Vector2{center.x + 14.0f, center.y + 14.0f}, 11.0f, theme.surface);
    DrawCircleV(Vector2{center.x + 14.0f, center.y + 14.0f}, 9.5f, color);
    Icons::draw(icon, Vector2{center.x + 14.0f, center.y + 14.0f}, 12.0f, WHITE, filled);
}

} // namespace

NotificationScreen::NotificationScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), mark_all_("Mark all read", Button::Style::Ghost), clear_("Clear", Button::Style::Ghost) {
    mark_all_.set_font_size(14.0f);
    clear_.set_font_size(14.0f);
}

std::string NotificationScreen::title() const { return "Notifications"; }

void NotificationScreen::update(float seconds) {
    const Rectangle c = content();
    const int me = ctx_.my_id();
    mark_all_.set_bounds(Rectangle{c.x + c.width - 196.0f, c.y + 8.0f, 116.0f, 32.0f});
    clear_.set_bounds(Rectangle{c.x + c.width - 76.0f, c.y + 8.0f, 60.0f, 32.0f});
    mark_all_.update(seconds);
    clear_.update(seconds);
    if (mark_all_.clicked()) {
        ctx_.notifications.mark_all_read(me);
    }
    if (clear_.clicked()) {
        AppContext* ctx = &ctx_;
        screens_.confirm("Clear notifications?", "This removes every notification in the list.", "Clear", true,
                         [ctx, me]() { ctx->notifications.clear(me); });
    }

    scroll_.set_bounds(Rectangle{c.x, c.y + 48.0f, c.width, c.height - 48.0f});
    scroll_.update(seconds);
    scroll_.begin_input();
    rows_.clear();
    float y = scroll_.content_top();
    for (Notification* notification : ctx_.notifications.for_user(me)) {
        const Rectangle row{c.x, y, c.width, 68.0f};
        rows_.push_back(Row{notification, row});
        if (Input::hover(row)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(row)) {
            ctx_.notifications.mark_read(notification->id());
            screens_.open_target(notification->target());  // the notification decides where to go
        }
        y += 68.0f;
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 16.0f);
}

void NotificationScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    const int unread = ctx_.notifications.unread_count(ctx_.my_id());
    Typography::draw(unread == 0 ? "All caught up" : std::to_string(unread) + " unread", c.x + 16.0f, c.y + 15.0f, 14.0f,
                     theme.text_muted, true);
    mark_all_.draw();
    clear_.draw();
    Paint::divider(c.x, c.x + c.width, c.y + 47.0f);
    scroll_.begin_draw();
    for (const Row& row : rows_) {
        if (!scroll_.is_visible(row.area.y, row.area.height)) continue;
        const Notification& n = *row.notification;
        if (!n.is_read()) {
            DrawRectangleRec(row.area, Fade(theme.accent, 0.07f));
        } else if (Input::hover(row.area)) {
            DrawRectangleRec(row.area, theme.surface_alt);
        }
        const Vector2 avatar_center{row.area.x + 38.0f, row.area.y + 32.0f};
        Avatar::paint(ctx_.images, ctx_.users.find(n.actor_id()), avatar_center, 21.0f);
        draw_kind_icon(n.kind(), avatar_center);
        const std::string time = n.created().label();
        const float time_width = Typography::measure(time, 12.0f);
        const float text_width = row.area.width - 90.0f - time_width - 24.0f;
        const auto lines = Typography::wrap(n.describe(ctx_.users.name_of(n.actor_id())), 14.0f, text_width);
        float text_y = row.area.y + (lines.size() > 1 ? 14.0f : 24.0f);
        for (std::size_t i = 0; i < lines.size() && i < 2; ++i) {
            const std::string line = i == 1 && lines.size() > 2 ? Typography::ellipsize(lines[i] + "...", 14.0f, text_width)
                                                                 : lines[i];
            Typography::draw(line, row.area.x + 72.0f, text_y, 14.0f, theme.text, !n.is_read() && i == 0);
            text_y += 19.0f;
        }
        Typography::draw(time, row.area.x + row.area.width - 30.0f - time_width, row.area.y + 25.0f, 12.0f, theme.text_muted);
        if (!n.is_read()) {
            DrawCircleV(Vector2{row.area.x + row.area.width - 16.0f, row.area.y + 32.0f}, 5.0f, theme.accent);
        }
        Paint::divider(row.area.x + 72.0f, row.area.x + row.area.width, row.area.y + row.area.height - 1.0f);
    }
    if (rows_.empty()) {
        Icons::draw(Icon::Bell, Vector2{c.x + c.width / 2.0f, scroll_.content_top() + 70.0f}, 48.0f, theme.border);
        Typography::draw_centered("No notifications", Rectangle{c.x, scroll_.content_top() + 106.0f, c.width, 20.0f}, 16.0f,
                                  theme.text_muted, true);
    }
    scroll_.end_draw();
    scroll_.draw();
}
