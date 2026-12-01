#include "ui/screens/GroupsScreen.h"

#include "core/Theme.h"
#include "models/Group.h"
#include "services/AppContext.h"
#include "services/GroupManager.h"
#include "services/UserManager.h"
#include "ui/Icons.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

GroupsScreen::GroupsScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), name_("New group name", 40), description_("What is it for? (optional)", 150),
      create_("Create study group"), groups_label_y_(0.0f), societies_label_y_(0.0f) {}

std::string GroupsScreen::title() const { return "Groups"; }

void GroupsScreen::update(float seconds) {
    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float x = c.x + 16.0f;
    const float width = c.width - 32.0f;
    float y = scroll_.content_top() + 12.0f;
    name_.set_bounds(Rectangle{x, y, width, 42.0f});
    y += 52.0f;
    description_.set_bounds(Rectangle{x, y, width, 42.0f});
    y += 52.0f;
    create_.set_bounds(Rectangle{x, y, width, 42.0f});
    y += 58.0f;
    name_.update(seconds);
    description_.update(seconds);
    create_.update(seconds);
    if (create_.clicked()) {
        Group* group = nullptr;
        if (screens_.attempt([&]() { group = ctx_.groups.create_study_group(ctx_.my_id(), name_.text(), description_.text()); })) {
            name_.clear();
            description_.clear();
            screens_.open_group(group->id());
        }
    }

    groups_.clear();
    societies_.clear();
    groups_label_y_ = y;
    y += 30.0f;
    for (Group* group : ctx_.groups.study_groups_for(ctx_.my_id())) {
        const Rectangle row{c.x, y, c.width, 58.0f};
        groups_.push_back(Row{group, row});
        if (Input::hover(row)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(row)) screens_.open_group(group->id());
        y += 58.0f;
    }
    if (groups_.empty()) y += 30.0f;
    societies_label_y_ = y + 8.0f;
    y += 38.0f;
    for (Group* group : ctx_.groups.societies()) {
        if (ctx_.users.find(group->account_id()) == nullptr) continue;
        const Rectangle row{c.x, y, c.width, 58.0f};
        societies_.push_back(Row{group, row});
        if (Input::hover(row)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(row)) screens_.open_society(group->account_id());
        y += 58.0f;
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 16.0f);
}

void GroupsScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    name_.draw();
    description_.draw();
    create_.draw();
    Typography::draw("MY STUDY GROUPS", c.x + 16.0f, groups_label_y_ + 8.0f, 12.0f, theme.text_muted, true);
    for (const Row& row : groups_) {
        if (Input::hover(row.area)) DrawRectangleRec(row.area, theme.surface_alt);
        DrawCircleV(Vector2{row.area.x + 38.0f, row.area.y + 29.0f}, 21.0f, Paint::tint_for(row.group->id() + 11));
        Icons::draw(Icon::Users, Vector2{row.area.x + 38.0f, row.area.y + 29.0f}, 24.0f, WHITE);
        Typography::draw(row.group->name(), row.area.x + 70.0f, row.area.y + 10.0f, 15.0f, theme.text, true);
        Typography::draw(std::to_string(row.group->member_count()) + " members  ·  " +
                             row.group->role_of(ctx_.my_id()).label(),
                         row.area.x + 70.0f, row.area.y + 31.0f, 13.0f, theme.text_muted);
    }
    if (groups_.empty()) {
        Typography::draw("You are not in a study group yet.", c.x + 16.0f, groups_label_y_ + 34.0f, 14.0f, theme.text_muted);
    }
    Typography::draw("SOCIETIES", c.x + 16.0f, societies_label_y_ + 8.0f, 12.0f, theme.text_muted, true);
    for (const Row& row : societies_) {
        if (Input::hover(row.area)) DrawRectangleRec(row.area, theme.surface_alt);
        Avatar::paint(ctx_.images, ctx_.users.find(row.group->account_id()), Vector2{row.area.x + 38.0f, row.area.y + 29.0f},
                      21.0f);
        Typography::draw(ctx_.users.name_of(row.group->account_id()), row.area.x + 70.0f, row.area.y + 10.0f, 15.0f,
                         theme.text, true);
        const bool member = row.group->is_member(ctx_.my_id());
        Typography::draw(std::to_string(row.group->member_count()) + " members" + (member ? "  ·  joined" : ""),
                         row.area.x + 70.0f, row.area.y + 31.0f, 13.0f, member ? theme.success : theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
