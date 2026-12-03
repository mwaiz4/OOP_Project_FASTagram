#include "ui/screens/ProfileScreen.h"
#include "core/Array.h"

#include "core/EventBus.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/Badge.h"
#include "models/Profile.h"
#include "services/AppContext.h"
#include "services/BadgeCatalog.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>

ProfileScreen::ProfileScreen(AppContext& ctx, ScreenManager& screens, int account_id, bool is_tab)
    : Screen(ctx, screens), account_id_(account_id), is_tab_(is_tab), grid_(ctx, screens), avatar_(ctx.images),
      primary_("Follow"), secondary_("Message", Button::Style::Outline),
      society_("Open society page", Button::Style::Outline), gear_(Icon::Gear, "Settings"), menu_(Icon::Dots, "More"),
      followers_rect_{0, 0, 0, 0}, following_rect_{0, 0, 0, 0}, header_height_(0.0f), grid_top_(0.0f),
      can_see_(false), show_saved_(false), posts_tab_{0, 0, 0, 0}, saved_tab_{0, 0, 0, 0} {
    primary_.set_font_size(15.0f);
    secondary_.set_font_size(15.0f);
    society_.set_font_size(15.0f);
}

int ProfileScreen::account_id() const { return is_tab_ ? ctx_.my_id() : account_id_; }

std::string ProfileScreen::title() const {
    const Account* account = ctx_.users.find(account_id());
    return account != nullptr ? "@" + account->username() : "Profile";
}

void ProfileScreen::on_show() {
    scroll_.scroll_to_top();
}

void ProfileScreen::update_top_bar(Rectangle bar, float seconds) {
    const bool own = account_id() == ctx_.my_id();
    gear_.set_visible(own);
    menu_.set_visible(!own && ctx_.users.find(account_id()) != nullptr);
    gear_.set_bounds(Rectangle{bar.x + bar.width - 50.0f, bar.y + 8.0f, 40.0f, 40.0f});
    menu_.set_bounds(Rectangle{bar.x + bar.width - 50.0f, bar.y + 8.0f, 40.0f, 40.0f});
    gear_.update(seconds);
    menu_.update(seconds);
    if (gear_.clicked()) {
        screens_.open_settings();  // the gear opens Settings
    }
    if (menu_.clicked()) {
        open_menu();
    }
}

void ProfileScreen::draw_top_bar(Rectangle) const {
    gear_.draw();
    menu_.draw();
}

void ProfileScreen::open_menu() {
    const Account* me = ctx_.me();
    const int other = account_id();
    if (me == nullptr) {
        return;
    }
    AppContext* ctx = &ctx_;
    ScreenManager* screens = &screens_;
    const int my_id = me->id();
    Array<std::pair<std::string, std::function<void()>>> options;
    if (me->has_blocked(other)) {
        options.emplace_back("Unblock", [=]() { screens->attempt([&]() { ctx->users.unblock(my_id, other); }); });
    } else {
        options.emplace_back("Block", [=]() {
            screens->confirm("Block this account?", "You will disappear from each other's feeds, search, chats and "
                             "notifications, and any follow between you ends.", "Block", true, [=]() {
                                 if (screens->attempt([&]() { ctx->users.block(my_id, other); })) {
                                     screens->toast("Blocked");
                                 }
                             });
        });
    }
    const bool muted = me->has_muted(other);
    options.emplace_back(muted ? "Unmute posts" : "Mute posts", [=]() {
        if (screens->attempt([&]() { ctx->users.set_muted(my_id, other, !muted); })) {
            screens->toast(muted ? "Unmuted" : "Their posts are hidden from your feed");
        }
    });
    const bool restricted = me->has_restricted(other);
    options.emplace_back(restricted ? "Unrestrict" : "Restrict comments", [=]() {
        if (screens->attempt([&]() { ctx->users.set_restricted(my_id, other, !restricted); })) {
            screens->toast(restricted ? "Unrestricted" : "Only you two will see their comments on your posts");
        }
    });
    screens_.choices("Options", options);
}

void ProfileScreen::primary_action() {
    const Account* me = ctx_.me();
    const Account* account = ctx_.users.find(account_id());
    if (me == nullptr || account == nullptr) {
        return;
    }
    if (account->id() == me->id()) {
        screens_.open_edit_profile();  // Edit opens the edit form
        return;
    }
    const int my_id = me->id();
    const int other = account->id();
    if (me->has_blocked(other)) {
        screens_.attempt([&]() { ctx_.users.unblock(my_id, other); });
    } else if (me->is_following(other)) {
        screens_.attempt([&]() { ctx_.users.unfollow(my_id, other); });
    } else if (ctx_.users.has_pending_request(my_id, other)) {
        ctx_.users.cancel_request(my_id, other);
        screens_.toast("Request cancelled");
    } else {
        FollowResult result = FollowResult::Followed;
        if (screens_.attempt([&]() { result = ctx_.users.follow(my_id, other); }) &&
            result == FollowResult::Requested) {
            screens_.toast("Follow request sent");
        }
    }
}

void ProfileScreen::secondary_action() {
    const int id = account_id();
    if (id == ctx_.my_id()) {
        // Export the profile summary as readable text (D5).
        screens_.attempt([&]() {
            const std::string path = ctx_.files.export_profile(ctx_.posts.profile_of(id, id));
            AppEvent event(EventType::ProfileExported);
            event.actor_id = id;
            ctx_.events.publish(event);
            screens_.alert("Summary exported", "Saved to " + path);
        });
        return;
    }
    screens_.open_chat_with(id);
}

void ProfileScreen::update(float seconds) {
    const Account* account = ctx_.users.find(account_id());
    const Account* me = ctx_.me();
    if (account == nullptr || me == nullptr) {
        if (!is_tab_) screens_.back();
        return;
    }
    const bool own = account->id() == me->id();
    can_see_ = account->content_visible_to(me);  // the one visibility rule
    if (!own) {
        show_saved_ = false;  // only your own collection has a tab
    }
    if (show_saved_) {
        grid_.set_posts(ctx_.posts.saved_posts(me->id()));
    } else {
        grid_.set_posts(can_see_ ? ctx_.posts.posts_by(account->id(), me->id()) : Array<Post*>());
    }

    // Button labels follow the relationship.
    if (own) {
        primary_.set_label("Edit profile");
        primary_.set_style(Button::Style::Outline);
        secondary_.set_label("Export summary");
    } else if (me->has_blocked(account->id())) {
        primary_.set_label("Unblock");
        primary_.set_style(Button::Style::Danger);
        secondary_.set_label("Message");
    } else if (me->is_following(account->id())) {
        primary_.set_label("Following");
        primary_.set_style(Button::Style::Outline);
        secondary_.set_label("Message");
    } else if (ctx_.users.has_pending_request(me->id(), account->id())) {
        primary_.set_label("Requested");
        primary_.set_style(Button::Style::Outline);
        secondary_.set_label("Message");
    } else {
        primary_.set_label(account->is_followed_by(me->id()) ? "Follow back" : "Follow");
        primary_.set_style(Button::Style::Primary);
        secondary_.set_label("Message");
    }
    secondary_.set_visible(!me->has_blocked(account->id()) && !account->has_blocked(me->id()));
    society_.set_visible(account->has_society_page());

    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float top = scroll_.content_top();
    avatar_.set_account(account);
    avatar_.set_bounds(Rectangle{c.x + 16.0f, top + 16.0f, 84.0f, 84.0f});
    avatar_.update(seconds);

    const float column = (c.width - 130.0f) / 3.0f;
    followers_rect_ = Rectangle{c.x + 118.0f + column, top + 28.0f, column, 52.0f};
    following_rect_ = Rectangle{c.x + 118.0f + 2.0f * column, top + 28.0f, column, 52.0f};
    if (can_see_ || own) {
        for (const Rectangle& r : {followers_rect_, following_rect_}) {
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (Input::clicked(followers_rect_)) screens_.open_people(account->id(), PeopleMode::Followers);
        if (Input::clicked(following_rect_)) screens_.open_people(account->id(), PeopleMode::Following);
    }

    float y = top + 116.0f;
    y += 26.0f + 22.0f;  // name, subtitle
    if (!account->bio().empty()) {
        y += Typography::wrapped_height(account->bio(), c.width - 32.0f, 15.0f) + 4.0f;
    }
    y += 26.0f;  // streak line
    const float half = (c.width - 40.0f) / 2.0f;
    primary_.set_bounds(Rectangle{c.x + 16.0f, y, secondary_.visible() ? half : c.width - 32.0f, 38.0f});
    secondary_.set_bounds(Rectangle{c.x + 24.0f + half, y, half, 38.0f});
    primary_.update(seconds);
    secondary_.update(seconds);
    if (primary_.clicked()) primary_action();
    if (secondary_.clicked()) secondary_action();
    y += 48.0f;
    if (society_.visible()) {
        society_.set_bounds(Rectangle{c.x + 16.0f, y, c.width - 32.0f, 38.0f});
        society_.update(seconds);
        if (society_.clicked()) screens_.open_society(account->id());
        y += 48.0f;
    }
    y += 96.0f;  // badges
    if (own) {
        // Posts | Saved tabs (P8).
        const float tab_width = c.width / 2.0f;
        posts_tab_ = Rectangle{c.x, y, tab_width, 40.0f};
        saved_tab_ = Rectangle{c.x + tab_width, y, tab_width, 40.0f};
        for (const Rectangle& r : {posts_tab_, saved_tab_}) {
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (Input::clicked(posts_tab_)) show_saved_ = false;
        if (Input::clicked(saved_tab_)) show_saved_ = true;
        y += 44.0f;
    }
    header_height_ = y - top;
    grid_top_ = y + 8.0f;
    const float grid_height = grid_.update(c.x, grid_top_, c.width, scroll_);
    scroll_.end_input();
    scroll_.set_content_height(header_height_ + 8.0f + std::max(grid_height, 140.0f) + 16.0f);
}

void ProfileScreen::draw() const {
    const Theme& theme = Theme::get();
    const Account* account = ctx_.users.find(account_id());
    const Account* me = ctx_.me();
    if (account == nullptr || me == nullptr) {
        return;
    }
    const Rectangle c = content();
    const Profile profile = ctx_.posts.profile_of(account->id(), me->id());
    scroll_.begin_draw();
    const float top = scroll_.content_top();
    avatar_.draw();

    // Counts come from the profile's const member functions (R1).
    const float column = (c.width - 130.0f) / 3.0f;
    const int counts[] = {can_see_ ? profile.post_count() : 0, profile.follower_count(), profile.following_count()};
    const char* labels[] = {"posts", "followers", "following"};
    for (int i = 0; i < 3; ++i) {
        const Rectangle cell{c.x + 118.0f + column * static_cast<float>(i), top + 28.0f, column, 52.0f};
        if (i > 0 && Input::hover(cell) && (can_see_ || account->id() == me->id())) {
            Paint::panel(cell, theme.surface_alt, 10.0f);
        }
        Typography::draw_centered(std::to_string(counts[i]), Rectangle{cell.x, cell.y + 4.0f, cell.width, 22.0f}, 20.0f,
                                  theme.text, true);
        Typography::draw_centered(labels[i], Rectangle{cell.x, cell.y + 28.0f, cell.width, 18.0f}, 13.0f, theme.text_muted);
    }

    float y = top + 116.0f;
    Typography::draw(account->display_name(), c.x + 16.0f, y, 19.0f, theme.text, true);
    Paint::pill(account->badge(), c.x + 24.0f + Typography::measure(account->display_name(), 19.0f, true), y + 1.0f,
                11.0f, theme.surface_alt, theme.text_muted);
    y += 26.0f;
    Typography::draw(account->subtitle(), c.x + 16.0f, y, 14.0f, theme.text_muted);
    if (account->is_private()) {
        Icons::draw(Icon::Lock, Vector2{c.x + 24.0f + Typography::measure(account->subtitle(), 14.0f), y + 8.0f}, 14.0f,
                    theme.text_muted);
    }
    y += 22.0f;
    if (!account->bio().empty()) {
        y += Typography::draw_wrapped(account->bio(), c.x + 16.0f, y, c.width - 32.0f, 15.0f, theme.text) + 4.0f;
    }
    const int streak = account->current_streak(Time::now());
    Typography::draw("Streak: " + std::to_string(streak) + (streak == 1 ? " day" : " days") + "   ·   Best: " +
                         std::to_string(account->best_streak()),
                     c.x + 16.0f, y + 2.0f, 13.0f, theme.text_muted, true);
    primary_.draw();
    secondary_.draw();
    society_.draw();

    // Badges: each one decided for itself whether it is earned (X8).
    const float badge_y = primary_.bounds().y + 48.0f + (society_.visible() ? 48.0f : 0.0f);
    Typography::draw("BADGES", c.x + 16.0f, badge_y + 4.0f, 12.0f, theme.text_muted, true);
    const auto earned = ctx_.badges.earned(profile);
    const auto& all = ctx_.badges.all();
    const float slot = (c.width - 32.0f) / static_cast<float>(all.size());
    for (std::size_t i = 0; i < all.size(); ++i) {
        const bool has = std::find(earned.begin(), earned.end(), all[i]) != earned.end();
        const Vector2 center{c.x + 16.0f + slot * (static_cast<float>(i) + 0.5f), badge_y + 44.0f};
        if (has) {
            DrawCircleV(center, 22.0f, Paint::tint_for(static_cast<int>(i) + 3));
            Icons::draw(Icon::Check, center, 22.0f, WHITE);
        } else {
            DrawRing(center, 20.5f, 22.0f, 0.0f, 360.0f, 36, theme.border);
            Icons::draw(Icon::Lock, center, 16.0f, theme.border);
        }
        Typography::draw_centered(Typography::ellipsize(all[i]->name(), 11.0f, slot - 4.0f, true),
                                  Rectangle{center.x - slot / 2.0f, center.y + 26.0f, slot, 14.0f}, 11.0f,
                                  has ? theme.text : theme.text_muted, true);
    }

    Paint::divider(c.x, c.x + c.width, grid_top_ - 4.0f);
    if (account->id() == me->id()) {
        const Rectangle tabs[] = {posts_tab_, saved_tab_};
        const char* names[] = {"Posts", "Saved"};
        for (int i = 0; i < 2; ++i) {
            const bool selected = (i == 1) == show_saved_;
            Icons::draw(i == 0 ? Icon::Photo : Icon::Bookmark,
                        Vector2{tabs[i].x + tabs[i].width / 2.0f - 30.0f, tabs[i].y + 20.0f}, 18.0f,
                        selected ? theme.text : theme.text_muted, selected && i == 1);
            Typography::draw(names[i], tabs[i].x + tabs[i].width / 2.0f - 14.0f, tabs[i].y + 11.0f, 15.0f,
                             selected ? theme.text : theme.text_muted, true);
            if (selected) {
                DrawRectangleRec(Rectangle{tabs[i].x + 24.0f, tabs[i].y + 38.0f, tabs[i].width - 48.0f, 2.0f}, theme.text);
            }
        }
    }
    if (show_saved_) {
        if (grid_.empty()) {
            Typography::draw_centered("Nothing saved yet", Rectangle{c.x, grid_top_ + 40.0f, c.width, 20.0f}, 16.0f,
                                      theme.text, true);
            Typography::draw_centered("Tap the bookmark on any post to keep it here.",
                                      Rectangle{c.x, grid_top_ + 66.0f, c.width, 18.0f}, 14.0f, theme.text_muted);
        } else {
            grid_.draw(scroll_);
        }
    } else if (account->is_hidden_from(me)) {
        Typography::draw_centered(me->has_blocked(account->id()) ? "You blocked this account" : "This account is not available",
                                  Rectangle{c.x, grid_top_ + 40.0f, c.width, 20.0f}, 16.0f, theme.text_muted, true);
    } else if (!can_see_) {
        Icons::draw(Icon::Lock, Vector2{c.x + c.width / 2.0f, grid_top_ + 44.0f}, 34.0f, theme.text_muted);
        Typography::draw_centered("This account is private", Rectangle{c.x, grid_top_ + 72.0f, c.width, 20.0f}, 16.0f,
                                  theme.text, true);
        Typography::draw_centered("Follow it to see its posts.", Rectangle{c.x, grid_top_ + 96.0f, c.width, 18.0f}, 14.0f,
                                  theme.text_muted);
    } else if (grid_.empty()) {
        Typography::draw_centered("No posts yet", Rectangle{c.x, grid_top_ + 40.0f, c.width, 20.0f}, 16.0f,
                                  theme.text_muted);
    } else {
        grid_.draw(scroll_);
    }
    scroll_.end_draw();
    scroll_.draw();
}
