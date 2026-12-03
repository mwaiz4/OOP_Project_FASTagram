#include "ui/screens/HomeScreen.h"
#include "core/Array.h"

#include "core/Theme.h"
#include "models/NoticePost.h"
#include "services/AppContext.h"
#include "services/ChatManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

HomeScreen::HomeScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), order_index_(0), list_(ctx, screens), chats_(Icon::Send, "Messages"),
      groups_(Icon::Users, "Study groups"), notice_(nullptr), notice_rect_{0, 0, 0, 0}, list_top_(0.0f),
      seen_posts_(-1), seen_users_(-1), seen_order_(99) {
    orders_ = {&newest_, &most_liked_, &following_};
    for (const FeedOrder* order : orders_) {
        order_chips_.emplace_back(order->name());
    }
}

void HomeScreen::on_show() {
    refresh(true);
}

void HomeScreen::refresh(bool force) {
    const int posts_revision = ctx_.posts.revision();
    const int users_revision = ctx_.users.revision();
    if (!force && posts_revision == seen_posts_ && users_revision == seen_users_ && order_index_ == seen_order_) {
        return;
    }
    seen_posts_ = posts_revision;
    seen_users_ = users_revision;
    seen_order_ = order_index_;
    // The feed holds whichever order it was given and calls it (F4).
    list_.set_posts(ctx_.posts.home_feed(ctx_.my_id(), *orders_[order_index_]));
    const Array<Post*> notices = ctx_.posts.notices(ctx_.my_id());
    notice_ = notices.empty() ? nullptr : notices.front();
}

void HomeScreen::update_top_bar(Rectangle bar, float seconds) {
    chats_.set_bounds(Rectangle{bar.x + bar.width - 50.0f, bar.y + 8.0f, 40.0f, 40.0f});
    groups_.set_bounds(Rectangle{bar.x + bar.width - 94.0f, bar.y + 8.0f, 40.0f, 40.0f});
    chats_.set_badge(ctx_.chats.unread_total(ctx_.my_id()));
    chats_.update(seconds);
    groups_.update(seconds);
    if (chats_.clicked()) {
        screens_.open_chats();
    }
    if (groups_.clicked()) {
        screens_.open_groups();
    }
}

void HomeScreen::draw_top_bar(Rectangle) const {
    groups_.draw();
    chats_.draw();
}

void HomeScreen::update(float seconds) {
    refresh(false);
    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();

    float y = scroll_.content_top() + 12.0f;
    if (notice_ != nullptr) {
        notice_rect_ = Rectangle{c.x + 16.0f, y, c.width - 32.0f, 64.0f};
        if (Input::hover(notice_rect_)) {
            Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (Input::clicked(notice_rect_)) {
            screens_.open_campus();  // a pinned notice opens the campus board
        }
        y += 76.0f;
    }
    float x = c.x + 16.0f;
    for (std::size_t i = 0; i < order_chips_.size(); ++i) {
        Chip& chip = order_chips_[i];
        chip.set_selected(i == order_index_);
        chip.set_bounds(Rectangle{x, y, chip.preferred_width(), 32.0f});
        x += chip.preferred_width() + 8.0f;
        chip.update(seconds);
        if (chip.clicked()) {
            order_index_ = i;
        }
    }
    y += 44.0f;
    list_top_ = y;
    const float height = list_.update(c.x, y, c.width, scroll_, seconds);
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + height + (list_.empty() ? 160.0f : 16.0f));
}

void HomeScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    if (notice_ != nullptr) {
        const auto* notice = static_cast<const NoticePost*>(notice_);
        Paint::panel(notice_rect_, Paint::blend(theme.surface, theme.warning, 0.14f), 14.0f);
        Paint::outline(notice_rect_, Paint::blend(theme.border, theme.warning, 0.5f), 14.0f, 1.2f);
        Icons::draw(Icon::Megaphone, Vector2{notice_rect_.x + 26.0f, notice_rect_.y + 32.0f}, 24.0f, theme.warning);
        Typography::draw("NOTICE", notice_rect_.x + 48.0f, notice_rect_.y + 11.0f, 12.0f, theme.warning, true);
        Typography::draw(Typography::ellipsize(notice->title(), 16.0f, notice_rect_.width - 70.0f, true),
                         notice_rect_.x + 48.0f, notice_rect_.y + 30.0f, 16.0f, theme.text, true);
        Icons::draw(Icon::ChevronRight, Vector2{notice_rect_.x + notice_rect_.width - 18.0f, notice_rect_.y + 32.0f},
                    18.0f, theme.text_muted);
    }
    for (const Chip& chip : order_chips_) {
        chip.draw();
    }
    list_.draw(scroll_);
    if (list_.empty()) {
        Typography::draw_centered("Your feed is empty", Rectangle{c.x, list_top_ + 30.0f, c.width, 24.0f}, 18.0f,
                                  theme.text, true);
        Typography::draw_centered("Follow people from Explore, or share your first post.",
                                  Rectangle{c.x, list_top_ + 60.0f, c.width, 20.0f}, 14.0f, theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
