#include "services/NetworkLink.h"

#include "core/AppEvent.h"
#include "core/EventBus.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/Chat.h"
#include "services/ChatManager.h"
#include "services/UserManager.h"

namespace {

constexpr char kSeparator = '\x1f';

Array<std::string> split(const std::string& payload) {
    Array<std::string> fields;
    std::size_t start = 0;
    for (;;) {
        const std::size_t at = payload.find(kSeparator, start);
        fields.push_back(payload.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) {
            return fields;
        }
        start = at + 1;
    }
}

int to_id(const std::string& text) {
    try {
        std::size_t used = 0;
        const int id = std::stoi(text, &used);
        return used == text.size() && id > 0 ? id : 0;
    } catch (const std::logic_error&) {
        return 0;
    }
}

} // namespace

NetworkLink::NetworkLink(UserManager& users, ChatManager& chats, EventBus& events)
    : users_(users), chats_(chats), events_(events), state_(State::Off), status_("Not connected"),
      port_(kDefaultPort), local_id_(0), remote_id_(0), started_(TcpSocket::startup()) {}

NetworkLink::~NetworkLink() {
    disconnect();
    if (started_) {
        TcpSocket::cleanup();
    }
}

NetworkLink::State NetworkLink::state() const { return state_; }
const std::string& NetworkLink::status() const { return status_; }
int NetworkLink::local_id() const { return local_id_; }
int NetworkLink::remote_id() const { return remote_id_; }
std::uint16_t NetworkLink::port() const { return port_; }
Array<std::string> NetworkLink::local_addresses() { return TcpSocket::local_addresses(); }

void NetworkLink::listen(std::uint16_t port, int local_id) {
    disconnect();
    if (!started_ || !listener_.listen(port)) {
        status_ = "Port " + std::to_string(port) + " cannot be used (taken, or blocked by the firewall)";
        throw ValidationError(status_);
    }
    port_ = port;
    local_id_ = local_id;
    state_ = State::Listening;
    status_ = "Waiting for the other computer on port " + std::to_string(port);
}

void NetworkLink::connect(const std::string& host, std::uint16_t port, int local_id) {
    disconnect();
    if (!started_ || !peer_.connect(host, port)) {
        status_ = "Cannot reach " + host;
        throw ValidationError(status_);
    }
    port_ = port;
    local_id_ = local_id;
    state_ = State::Connecting;
    status_ = "Connecting to " + host + "...";
}

void NetworkLink::disconnect() {
    peer_.close();
    listener_.close();
    in_.clear();
    out_.clear();
    received_ids_.clear();
    state_ = State::Off;
    remote_id_ = 0;
    status_ = "Not connected";
}

void NetworkLink::lost(const std::string& why) {
    peer_.close();
    in_.clear();
    out_.clear();
    remote_id_ = 0;
    // A waiting computer keeps waiting for the next connection.
    state_ = listener_.is_open() ? State::Listening : State::Off;
    status_ = why;
}

void NetworkLink::send_frame(const Array<std::string>& fields) {
    std::string payload;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) {
            payload += kSeparator;
        }
        payload += fields[i];
    }
    if (payload.size() > kMaxFrame) {
        payload.resize(kMaxFrame);
    }
    const auto size = static_cast<std::uint32_t>(payload.size());
    out_ += static_cast<char>((size >> 24) & 0xFF);
    out_ += static_cast<char>((size >> 16) & 0xFF);
    out_ += static_cast<char>((size >> 8) & 0xFF);
    out_ += static_cast<char>(size & 0xFF);
    out_ += payload;
    flush_out();
}

void NetworkLink::flush_out() {
    while (!out_.empty() && peer_.is_open()) {
        const int sent = peer_.send(out_);
        if (sent < 0) {
            lost("The connection was lost");
            return;
        }
        if (sent == 0) {
            return;  // the network is busy; the rest goes next frame
        }
        out_.erase(0, static_cast<std::size_t>(sent));
    }
}

void NetworkLink::update() {
    if (state_ == State::Listening && !peer_.is_open()) {
        TcpSocket incoming = listener_.accept();
        if (incoming.is_open()) {
            peer_ = std::move(incoming);
            state_ = State::Connected;
            status_ = "Connected to " + peer_.peer_address() + ", saying hello...";
            const Account* me = users_.find(local_id_);
            send_frame({"HELLO", me != nullptr ? me->username() : "unknown",
                        me != nullptr ? me->display_name() : "Unknown"});
        }
    }
    if (state_ == State::Connecting) {
        switch (peer_.connect_state()) {
        case TcpSocket::ConnectState::Pending:
            return;
        case TcpSocket::ConnectState::Failed:
            lost("The other computer did not answer");
            return;
        case TcpSocket::ConnectState::Connected: {
            state_ = State::Connected;
            status_ = "Connected to " + peer_.peer_address() + ", saying hello...";
            const Account* me = users_.find(local_id_);
            send_frame({"HELLO", me != nullptr ? me->username() : "unknown",
                        me != nullptr ? me->display_name() : "Unknown"});
            break;
        }
        }
    }
    if (state_ != State::Connected) {
        return;
    }
    if (!peer_.receive(in_)) {
        lost("The other computer disconnected");
        return;
    }
    // Take every whole frame that has arrived.
    while (in_.size() >= 4) {
        const std::uint32_t size = (static_cast<std::uint32_t>(static_cast<unsigned char>(in_[0])) << 24) |
                                   (static_cast<std::uint32_t>(static_cast<unsigned char>(in_[1])) << 16) |
                                   (static_cast<std::uint32_t>(static_cast<unsigned char>(in_[2])) << 8) |
                                   static_cast<std::uint32_t>(static_cast<unsigned char>(in_[3]));
        if (size > kMaxFrame) {
            lost("The other computer sent something FASTagram does not understand");
            return;
        }
        if (in_.size() < 4 + size) {
            break;  // the rest of this frame is still on its way
        }
        const std::string payload = in_.substr(4, size);
        in_.erase(0, 4 + size);
        handle_frame(payload);
        if (state_ != State::Connected) {
            return;
        }
    }
    flush_out();
}

void NetworkLink::handle_frame(const std::string& payload) {
    const Array<std::string> fields = split(payload);
    const std::string& kind = fields[0];
    if (kind == "HELLO" && fields.size() >= 3) {
        try {
            remote_id_ = users_.ensure_remote(fields[1], fields[2], peer_.peer_address());
            chats_.open_with(local_id_, remote_id_);
        } catch (const std::exception& error) {
            lost(std::string("Could not start the chat: ") + error.what());
            return;
        }
        status_ = "Connected to " + users_.name_of(remote_id_) + " (" + peer_.peer_address() + ")";
        send_waiting_messages();
    } else if (kind == "MSG" && fields.size() >= 3 && remote_id_ != 0) {
        const int their_id = to_id(fields[1]);
        if (their_id == 0) {
            return;
        }
        // Acknowledge even a repeat, so its sender stops waiting.
        send_frame({"ACK", fields[1]});
        if (received_ids_.insert(their_id).second) {
            chats_.receive_remote(remote_id_, local_id_, fields[2]);
        }
    } else if (kind == "ACK" && fields.size() >= 2 && remote_id_ != 0) {
        chats_.deliver_remote(local_id_, remote_id_, to_id(fields[1]));
    } else if (kind == "SEEN" && remote_id_ != 0) {
        chats_.seen_by_remote(local_id_, remote_id_);
    }
    // Unknown frames are ignored, so a newer version can add kinds.
}

void NetworkLink::send_waiting_messages() {
    for (const auto& waiting : chats_.undelivered(local_id_, remote_id_)) {
        send_frame({"MSG", std::to_string(waiting.first), waiting.second});
    }
}

void NetworkLink::on_event(const AppEvent& event) {
    if (state_ != State::Connected || remote_id_ == 0) {
        return;
    }
    if (event.type == EventType::MessageSent && event.actor_id == local_id_ && event.target_user_id == remote_id_) {
        send_frame({"MSG", std::to_string(event.message_id), event.detail});
    } else if (event.type == EventType::ChatSeen && event.actor_id == local_id_) {
        const Chat* chat = chats_.find(event.chat_id);
        if (chat != nullptr && chat->involves(remote_id_)) {
            send_frame({"SEEN"});
        }
    } else if (event.type == EventType::AccountDeleted &&
               (event.actor_id == remote_id_ || event.actor_id == local_id_)) {
        disconnect();
    }
}
