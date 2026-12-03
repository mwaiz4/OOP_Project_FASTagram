#include "ui/screens/GroupScreen.h"
#include "core/Array.h"

#include "core/Theme.h"
#include "models/Group.h"
#include "models/Post.h"
#include "models/PostFactory.h"
#include "services/AppContext.h"
#include "services/GroupManager.h"
#include "services/PostManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/views/PostCard.h"

GroupScreen::GroupScreen(AppContext& ctx, ScreenManager& screens, int group_id)
    : Screen(ctx, screens), group_id_(group_id), members_("Members", Button::Style::Outline),
      leave_("Leave", Button::Style::Outline), composer_("Write to the group...", 280), post_("Post"),
      list_(ctx, screens), header_bottom_(0.0f), can_view_(false) {
    members_.set_font_size(14.0f);
    leave_.set_font_size(14.0f);
    post_.set_font_size(14.0f);
}

std::string GroupScreen::title() const {
    const Group* group = ctx_.groups.find(group_id_);
    return group != nullptr ? group->name() : "Group";
}

void GroupScreen::update(float seconds) {
    Group* group = ctx_.groups.find(group_id_);
    if (group == nullptr) {
        screens_.back();
        return;
    }
    const GroupRole role = group->role_of(ctx_.my_id());  // permissions travel with the role
    can_view_ = role.can_view();
    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float top = scroll_.content_top();
    float y = top + 16.0f + 28.0f;
    if (!group->description().empty()) {
        y += Typography::wrapped_height(group->description(), c.width - 32.0f, 15.0f);
    }
    y += 30.0f;
    const bool owner = group->owner_id() == ctx_.my_id();
    leave_.set_visible(can_view_);
    leave_.set_label(owner ? "Delete group" : "Leave");
    leave_.set_style(owner ? Button::Style::Danger : Button::Style::Outline);
    members_.set_visible(can_view_);
    members_.set_bounds(Rectangle{c.x + 16.0f, y, 120.0f, 36.0f});
    leave_.set_bounds(Rectangle{c.x + 144.0f, y, 130.0f, 36.0f});
    members_.update(seconds);
    leave_.update(seconds);
    if (members_.clicked()) {
        screens_.open_people(group_id_, PeopleMode::Members);
    }
    if (leave_.clicked()) {
        AppContext* ctx = &ctx_;
        ScreenManager* screens = &screens_;
        const int group_id = group_id_;
        if (owner) {
            screens_.confirm("Delete this group?", "Its posts are deleted too.", "Delete", true, [=]() {
                if (screens->attempt([&]() { ctx->groups.delete_group(group_id, ctx->my_id()); })) screens->back();
            });
        } else {
            screens_.confirm("Leave this group?", "A moderator will need to add you again.", "Leave", false, [=]() {
                if (screens->attempt([&]() { ctx->groups.leave(group_id, ctx->my_id()); })) screens->back();
            });
        }
    }
    y += 52.0f;

    composer_.set_visible(role.can_post());
    post_.set_visible(role.can_post());
    if (role.can_post()) {
        composer_.set_bounds(Rectangle{c.x + 16.0f, y, c.width - 112.0f, 44.0f});
        post_.set_bounds(Rectangle{c.x + c.width - 88.0f, y + 3.0f, 72.0f, 38.0f});
        composer_.update(seconds);
        post_.update(seconds);
        if ((post_.clicked() || composer_.submitted()) && !composer_.text().empty()) {
            PostDraft draft;
            draft.type = PostType::Text;
            draft.caption = composer_.text();
            draft.group_id = group_id_;
            if (screens_.attempt([&]() { ctx_.posts.create_post(draft, ctx_.my_id()); })) {
                composer_.clear();
            }
        }
        y += 58.0f;
    }
    header_bottom_ = y;

    list_.set_posts(can_view_ ? ctx_.posts.group_feed(group_id_) : Array<Post*>());
    const float height = list_.update(c.x, y + 8.0f, c.width, scroll_, seconds);
    // Moderators and the owner may remove anyone's post; the role says so.
    remove_rects_.clear();
    remove_ids_.clear();
    for (std::size_t i = 0; i < list_.size(); ++i) {
        const Post& post = list_.card(i).post();
        if (role.can_delete_any_post() && post.author_id() != ctx_.my_id()) {
            const Rectangle area = list_.rect(i);
            const Rectangle r{area.x + area.width - 120.0f, area.y + 16.0f, 68.0f, 26.0f};
            remove_rects_.push_back(r);
            remove_ids_.push_back(post.id());
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            if (Input::clicked(r)) {
                const int post_id = post.id();
                AppContext* ctx = &ctx_;
                ScreenManager* screens = &screens_;
                screens_.confirm("Remove this post?", "You are removing it as a moderator.", "Remove", true, [=]() {
                    if (screens->attempt([&]() { ctx->posts.delete_group_post(post_id); })) {
                        screens->toast_with_undo("Post removed", [ctx]() { ctx->posts.undo_delete(); });
                    }
                });
            }
        }
    }
    scroll_.end_input();
    scroll_.set_content_height(y - top + 8.0f + height + 24.0f);
}

void GroupScreen::draw() const {
    const Group* group = ctx_.groups.find(group_id_);
    if (group == nullptr) return;
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    float y = scroll_.content_top() + 16.0f;
    Typography::draw(group->name(), c.x + 16.0f, y, 21.0f, theme.text, true);
    y += 28.0f;
    if (!group->description().empty()) {
        y += Typography::draw_wrapped(group->description(), c.x + 16.0f, y, c.width - 32.0f, 15.0f, theme.text_muted);
    }
    const GroupRole role = group->role_of(ctx_.my_id());
    Typography::draw(std::to_string(group->member_count()) + " members  ·  Private study group  ·  You: " + role.label(),
                     c.x + 16.0f, y + 6.0f, 13.0f, theme.text_muted, true);
    members_.draw();
    leave_.draw();
    composer_.draw();
    post_.draw();
    Paint::divider(c.x, c.x + c.width, header_bottom_);
    if (!can_view_) {
        Icons::draw(Icon::Lock, Vector2{c.x + c.width / 2.0f, header_bottom_ + 50.0f}, 32.0f, theme.text_muted);
        Typography::draw_centered("This group is private", Rectangle{c.x, header_bottom_ + 76.0f, c.width, 20.0f}, 15.0f,
                                  theme.text_muted, true);
    } else {
        list_.draw(scroll_);
        for (const Rectangle& r : remove_rects_) {
            Paint::panel(r, Fade(theme.danger, 0.12f), 13.0f);
            Typography::draw_centered("Remove", r, 12.0f, theme.danger, true);
        }
        if (list_.empty()) {
            Typography::draw_centered("No posts yet. Say something to the group!",
                                      Rectangle{c.x, header_bottom_ + 30.0f, c.width, 20.0f}, 14.0f, theme.text_muted);
        }
    }
    scroll_.end_draw();
    scroll_.draw();
}
