#include "ui/screens/PeopleListScreen.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "models/Group.h"
#include "services/AppContext.h"
#include "services/GroupManager.h"
#include "services/SearchEngine.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

PeopleListScreen::PeopleListScreen(AppContext& ctx, ScreenManager& screens, int id, PeopleMode mode)
    : Screen(ctx, screens), id_(id), mode_(mode), filter_("Search", 40), add_box_("Add by username", 20),
      add_("Add", Button::Style::Primary) {
    add_.set_font_size(14.0f);
}

std::string PeopleListScreen::title() const {
    switch (mode_) {
    case PeopleMode::Followers: return "Followers";
    case PeopleMode::Following: return "Following";
    case PeopleMode::Members: {
        const Group* group = ctx_.groups.find(id_);
        return group != nullptr ? group->name() + " · members" : "Members";
    }
    }
    return "People";
}

std::vector<Account*> PeopleListScreen::people() const {
    std::vector<Account*> result;
    if (mode_ == PeopleMode::Members) {
        if (const Group* group = ctx_.groups.find(id_)) {
            for (int member : group->member_ids()) {
                if (Account* account = ctx_.users.find(member)) {
                    result.push_back(account);
                }
            }
        }
    } else if (ctx_.users.find(id_) != nullptr) {
        result = mode_ == PeopleMode::Followers ? ctx_.users.followers_of(id_) : ctx_.users.following_of(id_);
    }
    // Blocked people vanish from every list (R4).
    std::vector<Account*> visible;
    for (Account* account : result) {
        if (!ctx_.users.are_hidden(ctx_.my_id(), account->id()) || account->id() == ctx_.my_id()) {
            visible.push_back(account);
        }
    }
    return visible;
}

void PeopleListScreen::update(float seconds) {
    const Rectangle c = content();
    Group* group = mode_ == PeopleMode::Members ? ctx_.groups.find(id_) : nullptr;
    if (mode_ == PeopleMode::Members && group == nullptr) {
        screens_.back();
        return;
    }
    const GroupRole my_role = group != nullptr ? group->role_of(ctx_.my_id()) : GroupRole();
    const bool can_add = group != nullptr && group->kind() == GroupKind::Study && my_role.can_add_members();

    filter_.set_bounds(Rectangle{c.x + 16.0f, c.y + 12.0f, c.width - 32.0f, 42.0f});
    filter_.update(seconds);
    float top = c.y + 64.0f;
    add_box_.set_visible(can_add);
    add_.set_visible(can_add);
    if (can_add) {
        add_box_.set_bounds(Rectangle{c.x + 16.0f, top, c.width - 112.0f, 42.0f});
        add_.set_bounds(Rectangle{c.x + c.width - 88.0f, top + 2.0f, 72.0f, 38.0f});
        add_box_.update(seconds);
        add_.update(seconds);
        if (add_.clicked() || add_box_.submitted()) {
            const std::string name = add_box_.text();
            if (screens_.attempt([&]() { ctx_.groups.add_member(id_, ctx_.my_id(), name); })) {
                add_box_.clear();
                screens_.toast("Added @" + Account::normalise_username(name));
            }
        }
        top += 54.0f;
    }

    scroll_.set_bounds(Rectangle{c.x, top, c.width, c.y + c.height - top});
    scroll_.update(seconds);
    scroll_.begin_input();
    rows_.clear();
    const std::string query = SearchEngine::normalise(filter_.text());
    float y = scroll_.content_top();
    for (Account* account : people()) {
        if (!query.empty() && SearchEngine::match_score(query, account->username()) == 0 &&
            SearchEngine::match_score(query, account->display_name()) == 0) {
            continue;
        }
        Row row{account, Rectangle{c.x, y, c.width, 60.0f}, {}, "", "", {}};
        const bool self = account->id() == ctx_.my_id();
        if (mode_ == PeopleMode::Members) {
            const GroupRole role = group->role_of(account->id());
            row.role = group->kind() == GroupKind::Society && role.kind() == GroupRole::Kind::Moderator ? "Committee"
                                                                                                         : role.label();
            const bool target_owner = account->id() == group->owner_id();
            if (my_role.can_change_roles() && !target_owner) {
                row.action_label = role.kind() == GroupRole::Kind::Moderator
                                       ? "Make member"
                                       : (group->kind() == GroupKind::Society ? "Add to committee" : "Make moderator");
            }
            if (my_role.can_add_members() && !target_owner && !self &&
                (role.kind() != GroupRole::Kind::Moderator || my_role.can_change_roles())) {
                row.remove = Rectangle{c.x + c.width - 44.0f, y + 16.0f, 28.0f, 28.0f};
            }
        } else if (!self) {
            const Account* me = ctx_.me();
            row.action_label = me != nullptr && me->is_following(account->id()) ? "Following"
                               : ctx_.users.has_pending_request(ctx_.my_id(), account->id()) ? "Requested"
                                                                                               : "Follow";
        }
        if (!row.action_label.empty()) {
            const float width = Typography::measure(row.action_label, 13.0f, true) + 26.0f;
            const float right = row.remove.width > 0.0f ? row.remove.x - 8.0f : c.x + c.width - 16.0f;
            row.action = Rectangle{right - width, y + 15.0f, width, 30.0f};
        }

        if (Input::hover(row.action) || Input::hover(row.remove) || Input::hover(row.area)) {
            Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        const int other = account->id();
        if (row.action.width > 0.0f && Input::clicked(row.action)) {
            if (mode_ == PeopleMode::Members) {
                const bool moderator = group->role_of(other).kind() == GroupRole::Kind::Moderator;
                screens_.attempt([&]() {
                    ctx_.groups.set_role(id_, ctx_.my_id(), other,
                                         moderator ? GroupRole::Kind::Member : GroupRole::Kind::Moderator);
                });
            } else if (row.action_label == "Following") {
                screens_.attempt([&]() { ctx_.users.unfollow(ctx_.my_id(), other); });
            } else if (row.action_label == "Requested") {
                ctx_.users.cancel_request(ctx_.my_id(), other);
            } else {
                screens_.attempt([&]() { ctx_.users.follow(ctx_.my_id(), other); });
            }
        } else if (row.remove.width > 0.0f && Input::clicked(row.remove)) {
            screens_.attempt([&]() { ctx_.groups.remove_member(id_, ctx_.my_id(), other); });
        } else if (Input::clicked(row.area)) {
            screens_.open_profile(other);
        }
        rows_.push_back(row);
        y += 60.0f;
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 16.0f);
}

void PeopleListScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    filter_.draw();
    add_box_.draw();
    add_.draw();
    scroll_.begin_draw();
    for (const Row& row : rows_) {
        if (!scroll_.is_visible(row.area.y, row.area.height)) continue;
        Avatar::paint(ctx_.images, row.account, Vector2{row.area.x + 38.0f, row.area.y + 30.0f}, 21.0f);
        const float text_right = row.action.width > 0.0f ? row.action.x - 8.0f : row.area.x + row.area.width - 16.0f;
        const float text_width = text_right - (row.area.x + 70.0f) - (row.role.empty() ? 0.0f : 0.0f);
        Typography::draw(Typography::ellipsize(row.account->display_name(), 15.0f, text_width, true), row.area.x + 70.0f,
                         row.area.y + 11.0f, 15.0f, theme.text, true);
        const std::string second = "@" + row.account->username() + (row.role.empty() ? "" : "  ·  " + row.role);
        Typography::draw(Typography::ellipsize(second, 13.0f, text_width), row.area.x + 70.0f, row.area.y + 32.0f, 13.0f,
                         theme.text_muted);
        if (row.action.width > 0.0f) {
            const bool filled = row.action_label == "Follow";
            Paint::panel(row.action, filled ? theme.accent : theme.surface_alt, 15.0f);
            Typography::draw_centered(row.action_label, row.action, 13.0f, filled ? theme.accent_text : theme.text, true);
        }
        if (row.remove.width > 0.0f) {
            Icons::draw(Icon::Close, Vector2{row.remove.x + 14.0f, row.remove.y + 14.0f}, 18.0f, theme.danger);
        }
    }
    if (rows_.empty()) {
        Typography::draw_centered("Nobody here yet", Rectangle{c.x, scroll_.content_top() + 30.0f, c.width, 20.0f}, 15.0f,
                                  theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
