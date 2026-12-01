#include "ui/screens/FollowRequestsScreen.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "models/FollowRequest.h"
#include "services/AppContext.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

FollowRequestsScreen::FollowRequestsScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens) {}

std::string FollowRequestsScreen::title() const { return "Follow requests"; }

void FollowRequestsScreen::update(float) {
    const Rectangle c = content();
    rows_.clear();
    float y = c.y + 8.0f;
    for (FollowRequest* request : ctx_.users.pending_requests_for(ctx_.my_id())) {
        Row row{request, Rectangle{c.x, y, c.width, 64.0f}, {}, {}};
        row.decline = Rectangle{c.x + c.width - 96.0f, y + 16.0f, 80.0f, 32.0f};
        row.accept = Rectangle{c.x + c.width - 184.0f, y + 16.0f, 80.0f, 32.0f};
        for (const Rectangle& r : {row.accept, row.decline}) {
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        const int id = request->id();
        if (Input::clicked(row.accept)) {
            screens_.attempt([&]() { ctx_.users.accept_request(id, ctx_.my_id()); });
        } else if (Input::clicked(row.decline)) {
            screens_.attempt([&]() { ctx_.users.decline_request(id, ctx_.my_id()); });
        } else if (Input::clicked(row.area)) {
            screens_.open_profile(request->from_id());
        }
        rows_.push_back(row);
        y += 64.0f;
    }
}

void FollowRequestsScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    for (const Row& row : rows_) {
        if (!row.request->is_pending()) continue;  // decided this frame
        const Account* from = ctx_.users.find(row.request->from_id());
        Avatar::paint(ctx_.images, from, Vector2{row.area.x + 38.0f, row.area.y + 32.0f}, 21.0f);
        const float width = row.accept.x - row.area.x - 80.0f;
        Typography::draw(Typography::ellipsize(ctx_.users.name_of(row.request->from_id()), 15.0f, width, true),
                         row.area.x + 70.0f, row.area.y + 13.0f, 15.0f, theme.text, true);
        Typography::draw(row.request->created().label(), row.area.x + 70.0f, row.area.y + 34.0f, 12.0f, theme.text_muted);
        Paint::panel(row.accept, theme.accent, 16.0f);
        Typography::draw_centered("Accept", row.accept, 13.0f, theme.accent_text, true);
        Paint::panel(row.decline, theme.surface_alt, 16.0f);
        Typography::draw_centered("Decline", row.decline, 13.0f, theme.text, true);
    }
    if (rows_.empty()) {
        Typography::draw_centered("No pending requests", Rectangle{c.x, c.y + 40.0f, c.width, 20.0f}, 15.0f, theme.text_muted);
        Typography::draw_centered("Requests appear here when your account is private.",
                                  Rectangle{c.x, c.y + 64.0f, c.width, 18.0f}, 13.0f, theme.text_muted);
    }
}
