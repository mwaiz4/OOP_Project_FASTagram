#pragma once

#include "core/Serializable.h"
#include "core/Time.h"

#include <string>
#include <vector>

class Message;

// A conversation between two accounts (M1). The chat owns its messages and
// computes its own summary line and unread count, so the chat list draws a
// row straight from the chat object.
class Chat : public Serializable {
public:
    Chat();
    Chat(int user_a, int user_b, const Time& created);
    ~Chat() override;

    Chat(const Chat&) = delete;
    Chat& operator=(const Chat&) = delete;

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    bool involves(int user_id) const;
    int other_than(int user_id) const;
    const Time& last_activity() const;

    void add(Message* message);  // takes ownership
    const std::vector<Message*>& messages() const;
    const Message* last() const;
    int max_message_id() const;

    std::string summary_for(int viewer_id) const;  // "You: see you at 5"
    int unread_for(int viewer_id) const;
    int mark_seen_by(int viewer_id);               // returns how many changed
    int mark_delivered_older_than(const Time& cutoff);

    // Messages are written inside their chat: tag, then the message itself.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    void clear();

    int id_;
    int user_a_;
    int user_b_;
    Time created_;
    std::vector<Message*> messages_;  // owned
    static int next_id_;
};
