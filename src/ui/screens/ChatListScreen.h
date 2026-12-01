#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <vector>

class Account;
class Chat;

// The chat list (M1). One row per chat, drawn from the chat object's own
// summary line and unread count. The search box starts a new chat.
class ChatListScreen : public Screen {
public:
    ChatListScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct ChatRow {
        Chat* chat;
        Rectangle area;
    };
    struct PersonRow {
        Account* account;
        Rectangle area;
    };

    TextBox search_;
    ScrollView scroll_;
    std::vector<ChatRow> chats_;
    std::vector<PersonRow> people_;
};
