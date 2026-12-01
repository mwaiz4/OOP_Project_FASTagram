#pragma once

#include "core/EventListener.h"

#include <string>
#include <vector>

class Chat;
class EventBus;
class FileManager;
class UserManager;

// Owns every chat (and through them every message) (M1-M3, M6). Delivery is
// simulated: a message becomes Delivered a second after it is sent and Seen
// when the other person opens the chat. Messages to the practice partner are
// seen and answered after a short delay. Saved to messages.dat.
class ChatManager : public EventListener {
public:
    static constexpr float kDeliverDelay = 1.0f;
    static constexpr float kBotSeenDelay = 1.0f;
    static constexpr float kBotReplyDelay = 2.0f;

    ChatManager(UserManager& users, EventBus& events);
    ~ChatManager() override;

    ChatManager(const ChatManager&) = delete;
    ChatManager& operator=(const ChatManager&) = delete;

    Chat* find(int chat_id) const;
    Chat* find_between(int a_id, int b_id) const;
    // The chat between two people, created if needed. PermissionError if blocked.
    Chat* open_with(int me_id, int other_id);
    // Newest activity first; chats with blocked people are hidden.
    std::vector<Chat*> chats_for(int account_id) const;

    void send_text(int chat_id, int sender_id, const std::string& text);
    void send_photo(int chat_id, int sender_id, const std::string& image_name);
    int mark_seen(int chat_id, int viewer_id);
    int unread_total(int account_id) const;

    void update(float seconds);  // delivery and the practice partner
    void on_event(const AppEvent& event) override;

    int revision() const;
    bool is_changed() const;
    void mark_changed();
    void save(const FileManager& files);
    void load(const FileManager& files);

private:
    struct PendingReply {
        int chat_id;
        float seen_at;
        float reply_at;
        bool seen_done;
        std::string text;
    };

    Chat* require_member(int chat_id, int account_id) const;
    void after_send(Chat* chat, int sender_id, const std::string& text);
    void clear();

    UserManager& users_;
    EventBus& events_;
    std::vector<Chat*> chats_;  // owned
    std::vector<PendingReply> replies_;
    float clock_;
    float deliver_timer_;
    bool changed_;
    int revision_;
};
