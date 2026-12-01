#pragma once

#include "models/Message.h"

class PhotoMessage : public Message {
public:
    PhotoMessage();
    PhotoMessage(int chat_id, int sender_id, const Time& sent, const std::string& image);

    const std::string& image() const;

    MessageType type() const override;
    std::string preview() const override;
    std::string image_name() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string image_;
};
