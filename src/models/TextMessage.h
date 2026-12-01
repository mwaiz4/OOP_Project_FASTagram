#pragma once

#include "models/Message.h"

#include <cstddef>

class TextMessage : public Message {
public:
    static constexpr std::size_t kMaxText = 1000;

    TextMessage();
    TextMessage(int chat_id, int sender_id, const Time& sent, const std::string& text);

    const std::string& text() const;

    MessageType type() const override;
    std::string preview() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    static std::string checked(const std::string& text);
    std::string text_;
};
