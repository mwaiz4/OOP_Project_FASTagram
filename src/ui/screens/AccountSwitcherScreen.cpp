#include "ui/screens/AccountSwitcherScreen.h"

#include "core/Session.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/UserManager.h"
#include "ui/Icons.h"
#include "ui/Input.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

AccountSwitcherScreen::AccountSwitcherScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), add_("Add another account", Button::Style::Outline) {}

std::string AccountSwitcherScreen::title() const { return "Switch account"; }

void AccountSwitcherScreen::update(float seconds) {
    const Rectangle c = content();
    rows_.clear();
    float y = c.y + 16.0f;
    for (int id : ctx_.session.open_accounts()) {
        const Rectangle row{c.x, y, c.width, 64.0f};
        rows_.push_back(Row{id, row});
        if (Input::hover(row)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(row) && id != ctx_.my_id()) {
            screens_.switch_account(id);  // one call on the session; no password
        }
        y += 64.0f;
    }
    add_.set_bounds(Rectangle{c.x + 16.0f, y + 16.0f, c.width - 32.0f, 44.0f});
    add_.update(seconds);
    if (add_.clicked()) {
        screens_.show_login(true);
    }
}

void AccountSwitcherScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    for (const Row& row : rows_) {
        const Account* account = ctx_.users.find(row.account_id);
        if (account == nullptr) continue;
        if (Input::hover(row.area)) DrawRectangleRec(row.area, theme.surface_alt);
        Avatar::paint(ctx_.images, account, Vector2{row.area.x + 40.0f, row.area.y + 32.0f}, 24.0f);
        Typography::draw(account->display_name(), row.area.x + 78.0f, row.area.y + 13.0f, 16.0f, theme.text, true);
        Typography::draw("@" + account->username() + "  ·  " + account->badge(), row.area.x + 78.0f, row.area.y + 35.0f,
                         13.0f, theme.text_muted);
        if (row.account_id == ctx_.my_id()) {
            Icons::draw(Icon::Check, Vector2{row.area.x + row.area.width - 32.0f, row.area.y + 32.0f}, 22.0f, theme.accent);
        }
    }
    add_.draw();
    Typography::draw_wrapped("Up to three accounts can stay signed in on this computer. Tap one to switch to it without "
                             "typing its password again.",
                             c.x + 16.0f, add_.bounds().y + 64.0f, c.width - 32.0f, 13.0f, theme.text_muted);
}
