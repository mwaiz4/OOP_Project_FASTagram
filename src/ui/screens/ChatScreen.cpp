#include "ui/screens/ChatScreen.h"

#include "core/Picture.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "models/Message.h"
#include "services/AppContext.h"
#include "services/ChatManager.h"
#include "services/ImageStore.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/views/BubbleFactory.h"
#include "ui/views/MessageBubble.h"

namespace {
constexpr float kInputBar = 64.0f;
constexpr float kPicker = 76.0f;
} // namespace

ChatScreen::ChatScreen(AppContext& ctx, ScreenManager& screens, int chat_id)
    : Screen(ctx, screens), chat_id_(chat_id), chat_(nullptr), built_count_(0), built_revision_(-1),
      input_("Message...", 1000), send_(Icon::Send, "Send"), photo_(Icon::Photo, "Send a picture"),
      avatar_(ctx.images), picker_open_(false), status_y_(0.0f), counter_(0) {
    input_.set_on_submit([this]() { send(); });
    art_ = ctx_.images.list("art");
    input_.focus();
}

ChatScreen::~ChatScreen() = default;

std::string ChatScreen::title() const {
    if (chat_ == nullptr) return "Chat";
    return ctx_.users.name_of(chat_->other_than(ctx_.my_id()));
}

bool ChatScreen::shows_bottom_bar() const { return false; }

void ChatScreen::update_top_bar(Rectangle bar, float seconds) {
    if (chat_ == nullptr) return;
    avatar_.set_account(ctx_.users.find(chat_->other_than(ctx_.my_id())));
    avatar_.set_bounds(Rectangle{bar.x + bar.width - 52.0f, bar.y + 10.0f, 36.0f, 36.0f});
    avatar_.update(seconds);
    if (avatar_.clicked()) {
        screens_.open_profile(chat_->other_than(ctx_.my_id()));
    }
}

void ChatScreen::draw_top_bar(Rectangle bar) const {
    if (chat_ == nullptr) return;
    const Account* other = ctx_.users.find(chat_->other_than(ctx_.my_id()));
    if (other != nullptr && other->is_bot()) {
        const Theme& theme = Theme::get();
        Typography::draw("Practice partner  ·  Active now", bar.x + 52.0f + Typography::measure(title(), 19.0f, true) + 10.0f,
                         bar.y + 22.0f, 12.0f, theme.success, true);
    }
    avatar_.draw();
}

void ChatScreen::rebuild(Chat& chat) {
    bubbles_.clear();
    const int me = ctx_.my_id();
    for (const Message* message : chat.messages()) {
        // Each kind of message brings its own bubble; the screen does not ask which.
        bubbles_.emplace_back(BubbleFactory::create(ctx_, *message, message->sender_id() == me));
    }
}

void ChatScreen::send() {
    const std::string text = input_.text();
    if (text.empty()) return;
    if (screens_.attempt([&]() { ctx_.chats.send_text(chat_id_, ctx_.my_id(), text); })) {
        input_.clear();
    }
}

void ChatScreen::send_picture(const std::string& name) {
    if (screens_.attempt([&]() { ctx_.chats.send_photo(chat_id_, ctx_.my_id(), name); })) {
        picker_open_ = false;
    }
}

void ChatScreen::update(float seconds) {
    chat_ = ctx_.chats.find(chat_id_);
    if (chat_ == nullptr || ctx_.users.are_hidden(ctx_.my_id(), chat_->other_than(ctx_.my_id()))) {
        screens_.back();
        return;
    }
    if (chat_->unread_for(ctx_.my_id()) > 0) {
        ctx_.chats.mark_seen(chat_id_, ctx_.my_id());  // opening the chat means seen
    }
    if (ctx_.chats.revision() != built_revision_) {
        built_revision_ = ctx_.chats.revision();
        rebuild(*chat_);
    }

    if (IsFileDropped()) {
        FilePathList files = LoadDroppedFiles();
        if (files.count > 0) {
            const std::string path = files.paths[0];
            screens_.attempt([&]() {
                const Picture picture = ctx_.images.load_picture(path).limited_to(1080);
                const std::string name = ctx_.images.save_picture(
                    picture, "chat", "c_" + std::to_string(Time::now().seconds()) + "_" + std::to_string(++counter_));
                send_picture(name);
            });
        }
        UnloadDroppedFiles(files);
    }

    const Rectangle c = content();
    const float bottom = kInputBar + (picker_open_ ? kPicker : 0.0f);
    scroll_.set_bounds(Rectangle{c.x, c.y, c.width, c.height - bottom});
    scroll_.update(seconds);
    rows_.clear();
    float y = scroll_.content_top() + 12.0f;
    status_y_ = 0.0f;
    const auto& messages = chat_->messages();
    int last_mine = -1;
    for (std::size_t i = 0; i < messages.size(); ++i) {
        if (messages[i]->sender_id() == ctx_.my_id()) last_mine = static_cast<int>(i);
    }
    for (std::size_t i = 0; i < bubbles_.size() && i < messages.size(); ++i) {
        const bool new_block = i == 0 || messages[i]->sent() - messages[i - 1]->sent() > 15 * Time::kMinute;
        if (new_block) y += 26.0f;  // a time label above this message
        const float height = bubbles_[i]->height(c.width);
        rows_.push_back(Rectangle{c.x, y, c.width, height});
        y += height;
        if (static_cast<int>(i) == last_mine) {
            status_y_ = y;
            y += 18.0f;
        }
    }
    const float total = y - scroll_.content_top() + 8.0f;
    const bool stick = scroll_.at_bottom() || built_count_ != bubbles_.size();
    scroll_.set_content_height(total);
    if (stick && built_count_ != bubbles_.size()) {
        scroll_.scroll_to_bottom();  // new messages scroll into view
    }
    built_count_ = bubbles_.size();

    const float bar_y = c.y + c.height - kInputBar;
    picker_rects_.clear();
    if (picker_open_) {
        const float top = bar_y - kPicker;
        for (std::size_t i = 0; i < art_.size() && i < 7; ++i) {
            const Rectangle r{c.x + 12.0f + static_cast<float>(i) * 64.0f, top + 8.0f, 58.0f, 58.0f};
            picker_rects_.push_back(r);
            if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            if (Input::clicked(r)) send_picture(art_[i]);
        }
    }
    photo_.set_bounds(Rectangle{c.x + 10.0f, bar_y + 12.0f, 40.0f, 40.0f});
    input_.set_bounds(Rectangle{c.x + 56.0f, bar_y + 10.0f, c.width - 112.0f, 44.0f});
    send_.set_bounds(Rectangle{c.x + c.width - 52.0f, bar_y + 12.0f, 40.0f, 40.0f});
    photo_.update(seconds);
    input_.update(seconds);
    send_.update(seconds);
    if (photo_.clicked()) picker_open_ = !picker_open_;
    if (send_.clicked()) send();
}

void ChatScreen::draw() const {
    if (chat_ == nullptr) return;
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    const auto& messages = chat_->messages();
    for (std::size_t i = 0; i < rows_.size() && i < messages.size(); ++i) {
        const bool new_block = i == 0 || messages[i]->sent() - messages[i - 1]->sent() > 15 * Time::kMinute;
        if (new_block) {
            const Message& m = *messages[i];
            Typography::draw_centered(m.sent().label() + "  " + m.sent().clock_text(),
                                      Rectangle{c.x, rows_[i].y - 22.0f, c.width, 16.0f}, 12.0f, theme.text_muted);
        }
        if (scroll_.is_visible(rows_[i].y, rows_[i].height)) {
            bubbles_[i]->draw(rows_[i]);
        }
    }
    // The message's state decides what is shown (M3).
    if (status_y_ > 0.0f) {
        for (auto it = messages.rbegin(); it != messages.rend(); ++it) {
            if ((*it)->sender_id() == ctx_.my_id()) {
                const std::string label = (*it)->status().label();
                const Color color = (*it)->status().is_seen() ? theme.accent : theme.text_muted;
                Typography::draw(label, c.x + c.width - 18.0f - Typography::measure(label, 12.0f, true), status_y_, 12.0f,
                                 color, true);
                break;
            }
        }
    }
    if (messages.empty()) {
        Typography::draw_centered("Say hello!", Rectangle{c.x, c.y + 40.0f, c.width, 20.0f}, 15.0f, theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();

    const float bar_y = c.y + c.height - kInputBar;
    if (picker_open_) {
        const Rectangle strip{c.x, bar_y - kPicker, c.width, kPicker};
        DrawRectangleRec(strip, theme.surface_alt);
        for (std::size_t i = 0; i < picker_rects_.size(); ++i) {
            Paint::picture(ctx_.images, art_[i], picker_rects_[i]);
        }
        Typography::draw("or drop a picture on the window", c.x + c.width - 210.0f, strip.y - 18.0f, 12.0f,
                         theme.text_muted);
    }
    DrawRectangleRec(Rectangle{c.x, bar_y, c.width, kInputBar}, theme.surface);
    Paint::divider(c.x, c.x + c.width, bar_y);
    photo_.draw();
    input_.draw();
    send_.draw();
}
