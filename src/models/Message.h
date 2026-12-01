#pragma once

#include "core/Serializable.h"
#include "core/Time.h"
#include "models/MessageStatus.h"

#include <cstdint>
#include <string>

enum class MessageType : std::uint8_t { Text = 1, Photo = 2 };

// The abstract base of every chat message (M2). The chat holds messages
// through this base and never checks which kind it has; the matching bubble
// view draws each kind in its own way.
class Message : public Serializable {
public:
    // Factory (D1): turns the type tag of a saved message into the right
    // derived class. Caller owns the result.
    static Message* create(std::uint8_t type_tag);

    Message();
    Message(int chat_id, int sender_id, const Time& sent);
    ~Message() override;

    Message(const Message&) = delete;
    Message& operator=(const Message&) = delete;

    static void set_next_id(int next_id);
    static int peek_next_id();

    int id() const;
    int chat_id() const;
    int sender_id() const;
    const Time& sent() const;
    const MessageStatus& status() const;
    bool mark_delivered();
    bool mark_seen();

    virtual MessageType type() const = 0;
    virtual std::string preview() const = 0;  // one line for the chat list
    virtual std::string image_name() const;   // empty unless it carries a picture

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int id_;
    int chat_id_;
    int sender_id_;
    Time sent_;
    MessageStatus status_;
    static int next_id_;
};
