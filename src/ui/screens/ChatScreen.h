#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <memory>
#include <string>
#include <vector>

class Chat;
class MessageBubble;

// 08 · Chat (M2, M3, M6). Bubbles of every message kind drawn through the
// MessageBubble base; the delivery state under my last message comes from
// the message's own status object.
class ChatScreen : public Screen {
public:
    ChatScreen(AppContext& ctx, ScreenManager& screens, int chat_id);
    ~ChatScreen() override;

    std::string title() const override;
    bool shows_bottom_bar() const override;
    void update(float seconds) override;
    void draw() const override;
    void update_top_bar(Rectangle bar, float seconds) override;
    void draw_top_bar(Rectangle bar) const override;

private:
    void rebuild(Chat& chat);
    void send();
    void send_picture(const std::string& name);

    int chat_id_;
    Chat* chat_;
    std::vector<std::unique_ptr<MessageBubble>> bubbles_;
    std::vector<Rectangle> rows_;
    std::size_t built_count_;
    int built_revision_;
    ScrollView scroll_;
    TextBox input_;
    IconButton send_;
    IconButton photo_;
    Avatar avatar_;
    bool picker_open_;
    std::vector<std::string> art_;
    std::vector<Rectangle> picker_rects_;
    float status_y_;
    int counter_;
};
