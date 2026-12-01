#include "ui/screens/ChatListScreen.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "services/AppContext.h"
#include "services/ChatManager.h"
#include "services/SearchEngine.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

ChatListScreen::ChatListScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), search_("Search people to message", 40) {}

std::string ChatListScreen::title() const { return "Messages"; }

void ChatListScreen::update(float seconds) {
    const Rectangle c = content();
    search_.set_bounds(Rectangle{c.x + 16.0f, c.y + 12.0f, c.width - 32.0f, 42.0f});
    search_.update(seconds);
    scroll_.set_bounds(Rectangle{c.x, c.y + 64.0f, c.width, c.height - 64.0f});
    scroll_.update(seconds);
    scroll_.begin_input();
    chats_.clear();
    people_.clear();
    float y = scroll_.content_top();
    if (!search_.text().empty()) {
        for (const SearchResult& result : ctx_.search.find_people(search_.text(), ctx_.my_id())) {
            if (result.account()->id() == ctx_.my_id()) continue;
            const Rectangle row{c.x, y, c.width, 60.0f};
            people_.push_back(PersonRow{result.account(), row});
            if (Input::hover(row)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            if (Input::clicked(row)) {
                screens_.open_chat_with(result.account()->id());
                search_.clear();
            }
            y += 60.0f;
        }
    } else {
        for (Chat* chat : ctx_.chats.chats_for(ctx_.my_id())) {
            const Rectangle row{c.x, y, c.width, 70.0f};
            chats_.push_back(ChatRow{chat, row});
            if (Input::hover(row)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            if (Input::clicked(row)) screens_.open_chat(chat->id());
            y += 70.0f;
        }
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 16.0f);
}

void ChatListScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    search_.draw();
    scroll_.begin_draw();
    for (const PersonRow& row : people_) {
        if (Input::hover(row.area)) DrawRectangleRec(row.area, theme.surface_alt);
        Avatar::paint(ctx_.images, row.account, Vector2{row.area.x + 38.0f, row.area.y + 30.0f}, 21.0f);
        Typography::draw(row.account->display_name(), row.area.x + 70.0f, row.area.y + 11.0f, 15.0f, theme.text, true);
        Typography::draw("@" + row.account->username(), row.area.x + 70.0f, row.area.y + 32.0f, 13.0f, theme.text_muted);
    }
    const int me = ctx_.my_id();
    for (const ChatRow& row : chats_) {
        if (!scroll_.is_visible(row.area.y, row.area.height)) continue;
        if (Input::hover(row.area)) DrawRectangleRec(row.area, theme.surface_alt);
        const Account* other = ctx_.users.find(row.chat->other_than(me));
        const int unread = row.chat->unread_for(me);
        Avatar::paint(ctx_.images, other, Vector2{row.area.x + 40.0f, row.area.y + 35.0f}, 24.0f);
        const std::string time = row.chat->last_activity().label();
        const float time_width = Typography::measure(time, 12.0f);
        const float text_width = row.area.width - 90.0f - time_width - 30.0f;
        Typography::draw(Typography::ellipsize(other != nullptr ? other->display_name() : "Deleted user", 15.0f, text_width,
                                               true),
                         row.area.x + 76.0f, row.area.y + 14.0f, 15.0f, theme.text, true);
        // The row is drawn from the chat object's own summary (M1).
        Typography::draw(Typography::ellipsize(row.chat->summary_for(me), 14.0f, text_width + time_width),
                         row.area.x + 76.0f, row.area.y + 38.0f, 14.0f, unread > 0 ? theme.text : theme.text_muted, unread > 0);
        Typography::draw(time, row.area.x + row.area.width - 16.0f - time_width, row.area.y + 16.0f, 12.0f, theme.text_muted);
        if (unread > 0) {
            Paint::badge_count(Vector2{row.area.x + row.area.width - 28.0f, row.area.y + 46.0f}, unread);
        }
    }
    if (chats_.empty() && people_.empty()) {
        Typography::draw_centered(search_.text().empty() ? "No chats yet. Search for someone to message."
                                                         : "No people found",
                                  Rectangle{c.x, scroll_.content_top() + 30.0f, c.width, 20.0f}, 14.0f, theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
