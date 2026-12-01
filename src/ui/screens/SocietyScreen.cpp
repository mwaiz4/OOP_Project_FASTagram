#include "ui/screens/SocietyScreen.h"

#include "core/Theme.h"
#include "models/Group.h"
#include "models/SocietyAccount.h"
#include "services/AppContext.h"
#include "services/GroupManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

SocietyScreen::SocietyScreen(AppContext& ctx, ScreenManager& screens, int account_id)
    : Screen(ctx, screens), account_id_(account_id), join_("Join society"),
      members_("Members", Button::Style::Outline), list_(ctx, screens), header_bottom_(0.0f) {}

std::string SocietyScreen::title() const { return "Society"; }

void SocietyScreen::update(float seconds) {
    const auto* society = dynamic_cast<const SocietyAccount*>(ctx_.users.find(account_id_));
    Group* group = nullptr;
    if (society != nullptr) {
        screens_.attempt([&]() { group = ctx_.groups.ensure_society_group(account_id_); });
    }
    if (society == nullptr || group == nullptr) {
        screens_.back();
        return;
    }
    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float top = scroll_.content_top();
    float y = top + 168.0f;
    if (!society->description().empty()) {
        y += Typography::wrapped_height(society->description(), c.width - 64.0f, 15.0f) + 8.0f;
    }
    const bool member = group->is_member(ctx_.my_id());
    const bool self = account_id_ == ctx_.my_id();
    join_.set_visible(!self);
    join_.set_label(member ? "Leave society" : "Join society");
    join_.set_style(member ? Button::Style::Outline : Button::Style::Primary);
    const float half = (c.width - 40.0f) / 2.0f;
    join_.set_bounds(Rectangle{c.x + 16.0f, y, half, 40.0f});
    members_.set_bounds(self ? Rectangle{c.x + 16.0f, y, c.width - 32.0f, 40.0f}
                             : Rectangle{c.x + 24.0f + half, y, half, 40.0f});
    join_.update(seconds);
    members_.update(seconds);
    const int group_id = group->id();
    if (join_.clicked()) {
        if (member) {
            screens_.attempt([&]() { ctx_.groups.leave(group_id, ctx_.my_id()); });
        } else if (screens_.attempt([&]() { ctx_.groups.join(group_id, ctx_.my_id()); })) {
            screens_.toast("Welcome to " + society->display_name());
        }
    }
    if (members_.clicked()) {
        screens_.open_people(group_id, PeopleMode::Members);
    }
    y += 56.0f;

    // The committee is the society itself plus its moderators.
    committee_ = {group->owner_id()};
    for (int id : group->ids_with_role(GroupRole::Kind::Moderator)) {
        committee_.push_back(id);
    }
    committee_rects_.clear();
    y += 26.0f;
    for (std::size_t i = 0; i < committee_.size() && i < 8; ++i) {
        const Rectangle r{c.x + 16.0f + static_cast<float>(i) * 54.0f, y, 46.0f, 46.0f};
        committee_rects_.push_back(r);
        if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(r)) screens_.open_profile(committee_[i]);
    }
    y += 66.0f;
    header_bottom_ = y;
    list_.set_posts(ctx_.posts.posts_by(account_id_, ctx_.my_id()));
    const float height = list_.update(c.x, y + 34.0f, c.width, scroll_, seconds);
    scroll_.end_input();
    scroll_.set_content_height(y - top + 34.0f + height + 24.0f);
}

void SocietyScreen::draw() const {
    const auto* society = dynamic_cast<const SocietyAccount*>(ctx_.users.find(account_id_));
    const Group* group = ctx_.groups.society_group(account_id_);
    if (society == nullptr || group == nullptr) return;
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    const float top = scroll_.content_top();
    Avatar::paint(ctx_.images, society, Vector2{c.x + c.width / 2.0f, top + 56.0f}, 42.0f);
    Typography::draw_centered(society->display_name(), Rectangle{c.x, top + 108.0f, c.width, 24.0f}, 21.0f, theme.text, true);
    Typography::draw_centered("Society account  ·  " + std::to_string(group->member_count()) + " members",
                              Rectangle{c.x, top + 136.0f, c.width, 18.0f}, 14.0f, theme.text_muted);
    if (!society->description().empty()) {
        const auto lines = Typography::wrap(society->description(), 15.0f, c.width - 64.0f);
        float y = top + 164.0f;
        for (const std::string& line : lines) {
            Typography::draw_centered(line, Rectangle{c.x, y, c.width, 18.0f}, 15.0f, theme.text);
            y += Typography::line_height(15.0f);
        }
    }
    join_.draw();
    members_.draw();
    const float committee_y = members_.bounds().y + 56.0f;
    Typography::draw("COMMITTEE", c.x + 16.0f, committee_y + 4.0f, 12.0f, theme.text_muted, true);
    for (std::size_t i = 0; i < committee_rects_.size(); ++i) {
        const Rectangle r = committee_rects_[i];
        Avatar::paint(ctx_.images, ctx_.users.find(committee_[i]), Vector2{r.x + 23.0f, r.y + 23.0f}, 21.0f,
                      Input::hover(r));
    }
    Paint::divider(c.x, c.x + c.width, header_bottom_ + 4.0f);
    Typography::draw("POSTS", c.x + 16.0f, header_bottom_ + 14.0f, 12.0f, theme.text_muted, true);
    list_.draw(scroll_);
    if (list_.empty()) {
        Typography::draw("No posts yet", c.x + 16.0f, header_bottom_ + 44.0f, 14.0f, theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
