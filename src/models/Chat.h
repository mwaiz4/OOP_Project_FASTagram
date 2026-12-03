#pragma once

#include "core/Serializable.h"
#include "core/Time.h"

#include <string>
#include "core/Array.h"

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
    int user_a() const;
    int user_b() const;
    const Time& last_activity() const;

    void add(Message* message);  // takes ownership
    const Array<Message*>& messages() const;
    const Message* last() const;
    int max_message_id() const;

    std::string summary_for(int viewer_id) const;  // "You: see you at 5"
    int unread_for(int viewer_id) const;
    int mark_seen_by(int viewer_id);               // returns how many changed
    // Messages sent up to the cutoff become Delivered, except those of
    // skip_sender (whose messages wait for the network to confirm, B2).
    int mark_delivered_older_than(const Time& cutoff, int skip_sender = 0);
    // One message becomes Delivered (the other computer confirmed it).
    bool mark_delivered(int message_id);

    // Messages are written inside their chat: tag, then the message itself.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    void clear();

    int id_;
    int user_a_;
    int user_b_;
    Time created_;
    Array<Message*> messages_;  // owned
    static int next_id_;
};
