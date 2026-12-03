#include "services/ChatManager.h"
#include "core/Array.h"

#include "core/BinaryIO.h"
#include "core/EventBus.h"
#include "core/PermissionError.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/BotAccount.h"
#include "models/Chat.h"
#include "models/PhotoMessage.h"
#include "models/TextMessage.h"
#include "services/FileManager.h"
#include "services/UserManager.h"

#include <algorithm>
#include <istream>
#include <ostream>

ChatManager::ChatManager(UserManager& users, EventBus& events)
    : users_(users), events_(events), clock_(0.0f), deliver_timer_(0.0f), changed_(false),
      revision_(0) {}

ChatManager::~ChatManager() {
    clear();
}

void ChatManager::clear() {
    for (Chat* chat : chats_) {
        delete chat;
    }
    chats_.clear();
    replies_.clear();
}

Chat* ChatManager::find(int chat_id) const {
    for (Chat* chat : chats_) {
        if (chat->id() == chat_id) {
            return chat;
        }
    }
    return nullptr;
}

Chat* ChatManager::find_between(int a_id, int b_id) const {
    for (Chat* chat : chats_) {
        if (chat->involves(a_id) && chat->involves(b_id)) {
            return chat;
        }
    }
    return nullptr;
}

Chat* ChatManager::open_with(int me_id, int other_id) {
    if (users_.find(me_id) == nullptr || users_.find(other_id) == nullptr) {
        throw ValidationError("That account no longer exists");
    }
    if (users_.are_hidden(me_id, other_id)) {
        throw PermissionError("You cannot message this account");
    }
    if (Chat* existing = find_between(me_id, other_id)) {
        return existing;
    }
    auto* chat = new Chat(me_id, other_id, Time::now());
    chats_.push_back(chat);
    mark_changed();
    return chat;
}

Array<Chat*> ChatManager::chats_for(int account_id) const {
    Array<Chat*> result;
    for (Chat* chat : chats_) {
        if (chat->involves(account_id) &&
            !users_.are_hidden(account_id, chat->other_than(account_id))) {
            result.push_back(chat);
        }
    }
    std::sort(result.begin(), result.end(), [](const Chat* a, const Chat* b) {
        return b->last_activity() < a->last_activity();
    });
    return result;
}

Chat* ChatManager::require_member(int chat_id, int account_id) const {
    Chat* chat = find(chat_id);
    if (chat == nullptr || !chat->involves(account_id)) {
        throw ValidationError("That chat no longer exists");
    }
    if (users_.are_hidden(account_id, chat->other_than(account_id))) {
        throw PermissionError("You cannot message this account");
    }
    return chat;
}

void ChatManager::send_text(int chat_id, int sender_id, const std::string& text) {
    Chat* chat = require_member(chat_id, sender_id);
    chat->add(new TextMessage(chat_id, sender_id, Time::now(), text));
    after_send(chat, sender_id, text);
}

void ChatManager::send_photo(int chat_id, int sender_id, const std::string& image_name) {
    Chat* chat = require_member(chat_id, sender_id);
    chat->add(new PhotoMessage(chat_id, sender_id, Time::now(), image_name));
    after_send(chat, sender_id, "(sent a photo)");
}

void ChatManager::after_send(Chat* chat, int sender_id, const std::string& text) {
    mark_changed();
    const int other = chat->other_than(sender_id);
    AppEvent event{EventType::MessageSent};
    event.actor_id = sender_id;
    event.target_user_id = other;
    event.chat_id = chat->id();
    event.message_id = chat->last() != nullptr ? chat->last()->id() : 0;
    event.detail = text;  // the network link sends it on (B2); the log never writes it
    events_.publish(event);

    const BotAccount* bot = users_.bot();
    if (bot != nullptr && other == bot->id()) {
        replies_.push_back(PendingReply{chat->id(), clock_ + kBotSeenDelay,
                                        clock_ + kBotReplyDelay, false, text});
    }
}

int ChatManager::mark_seen(int chat_id, int viewer_id) {
    Chat* chat = find(chat_id);
    if (chat == nullptr || !chat->involves(viewer_id)) {
        return 0;
    }
    const int changed = chat->mark_seen_by(viewer_id);
    if (changed > 0) {
        mark_changed();
        AppEvent event{EventType::ChatSeen};
        event.actor_id = viewer_id;
        event.chat_id = chat_id;
        events_.publish(event);
    }
    return changed;
}

int ChatManager::unread_total(int account_id) const {
    int total = 0;
    for (const Chat* chat : chats_for(account_id)) {
        total += chat->unread_for(account_id);
    }
    return total;
}

void ChatManager::receive_remote(int remote_id, int local_id, const std::string& text) {
    Chat* chat = open_with(local_id, remote_id);
    auto* message = new TextMessage(chat->id(), remote_id, Time::now(), text);
    chat->add(message);
    message->mark_delivered();  // it is here
    after_send(chat, remote_id, text);
}

void ChatManager::deliver_remote(int local_id, int remote_id, int message_id) {
    Chat* chat = find_between(local_id, remote_id);
    if (chat != nullptr && chat->mark_delivered(message_id)) {
        mark_changed();
    }
}

void ChatManager::seen_by_remote(int local_id, int remote_id) {
    Chat* chat = find_between(local_id, remote_id);
    if (chat != nullptr && chat->mark_seen_by(remote_id) > 0) {
        mark_changed();
    }
}

Array<std::pair<int, std::string>> ChatManager::undelivered(int local_id, int remote_id) const {
    Array<std::pair<int, std::string>> waiting;
    const Chat* chat = find_between(local_id, remote_id);
    if (chat == nullptr) {
        return waiting;
    }
    for (const Message* message : chat->messages()) {
        if (message->sender_id() == local_id && message->status().state() == MessageStatus::State::Sent) {
            waiting.emplace_back(message->id(), message->preview());
        }
    }
    return waiting;
}

void ChatManager::update(float seconds) {
    clock_ += seconds;

    deliver_timer_ += seconds;
    if (deliver_timer_ >= kDeliverDelay) {
        deliver_timer_ = 0.0f;
        const Time cutoff(std::max<Time::seconds_type>(0, Time::now().seconds() - 1));
        for (Chat* chat : chats_) {
            // In a chat with a remote person, our side waits for their computer.
            int waits = 0;
            const Account* a = users_.find(chat->user_a());
            const Account* b = users_.find(chat->user_b());
            if (a != nullptr && a->is_remote()) waits = chat->user_b();
            if (b != nullptr && b->is_remote()) waits = chat->user_a();
            if (chat->mark_delivered_older_than(cutoff, waits) > 0) {
                mark_changed();
            }
        }
    }

    const BotAccount* bot = users_.bot();
    for (auto it = replies_.begin(); it != replies_.end();) {
        Chat* chat = find(it->chat_id);
        if (bot == nullptr || chat == nullptr) {
            it = replies_.erase(it);
            continue;
        }
        if (!it->seen_done && clock_ >= it->seen_at) {
            it->seen_done = true;
            if (chat->mark_seen_by(bot->id()) > 0) {
                mark_changed();
            }
        }
        if (clock_ >= it->reply_at) {
            const std::string reply = bot->reply_to(it->text);
            const int chat_id = it->chat_id;
            it = replies_.erase(it);
            chat->add(new TextMessage(chat_id, bot->id(), Time::now(), reply));
            after_send(chat, bot->id(), reply);  // announced like any message
            continue;
        }
        ++it;
    }
}

void ChatManager::on_event(const AppEvent& event) {
    if (event.type != EventType::AccountDeleted) {
        return;
    }
    // Chats with a deleted account go with it.
    for (auto it = chats_.begin(); it != chats_.end();) {
        if ((*it)->involves(event.actor_id)) {
            delete *it;
            it = chats_.erase(it);
        } else {
            ++it;
        }
    }
    mark_changed();
}

int ChatManager::revision() const { return revision_; }
bool ChatManager::is_changed() const { return changed_; }

void ChatManager::mark_changed() {
    changed_ = true;
    ++revision_;
}

void ChatManager::save(const FileManager& files) {
    files.save_binary("messages.dat", [this](std::ostream& out) {
        BinaryIO::write_header(out, static_cast<std::uint32_t>(chats_.size()));
        for (const Chat* chat : chats_) {
            BinaryIO::write_record(out, 1, *chat);
        }
    });
    changed_ = false;
}

void ChatManager::load(const FileManager& files) {
    Array<Chat*> loaded;
    try {
        files.load_binary("messages.dat", [&loaded](std::istream& in) {
            const std::uint32_t count = BinaryIO::read_header(in);
            for (std::uint32_t i = 0; i < count; ++i) {
                std::string bytes;
                if (BinaryIO::read_record(in, bytes) != 1) {
                    throw std::runtime_error("unknown chat type tag");
                }
                auto* chat = new Chat();
                loaded.push_back(chat);
                BinaryIO::read_into(bytes, *chat);
            }
        });
    } catch (...) {
        for (Chat* chat : loaded) {
            delete chat;
        }
        throw;
    }
    clear();
    chats_ = loaded;
    int max_chat = 0;
    int max_message = 0;
    for (const Chat* chat : chats_) {
        max_chat = std::max(max_chat, chat->id());
        max_message = std::max(max_message, chat->max_message_id());
    }
    Chat::set_next_id(std::max(Chat::peek_next_id(), max_chat + 1));
    Message::set_next_id(std::max(Message::peek_next_id(), max_message + 1));
    changed_ = false;
    ++revision_;
}
