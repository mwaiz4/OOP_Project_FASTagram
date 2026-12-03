#pragma once

#include "core/Array.h"
#include "core/EventListener.h"
#include "platform/TcpSocket.h"

#include <cstdint>
#include <set>
#include <string>

class ChatManager;
class EventBus;
class UserManager;

// Messages between two computers (B2, bonus). One computer waits for a
// connection, the other connects to its address; after a short hello each
// side knows the other as a RemoteAccount and their chat works like any
// other. The link is a listener: when the signed-in person sends a message to
// the connected remote account it goes over the wire, and what arrives is
// handed to ChatManager, so the chat screens never know about the network.
//
// Wire format, both directions: frames of a 4-byte big-endian length then
// fields separated by the unit separator (0x1F):
//   HELLO <username> <display name>       who is on this side
//   MSG   <message id> <text>             a chat message
//   ACK   <message id>                    it arrived      -> Delivered (M3)
//   SEEN                                  the chat was read -> Seen (M3)
//
// Messages written while disconnected wait as "Sent" and go out at the next
// hello. Ownership: the link owns its two sockets.
class NetworkLink : public EventListener {
public:
    enum class State { Off, Listening, Connecting, Connected };

    static constexpr std::uint16_t kDefaultPort = 50505;
    static constexpr std::size_t kMaxFrame = 64 * 1024;

    NetworkLink(UserManager& users, ChatManager& chats, EventBus& events);
    ~NetworkLink() override;

    NetworkLink(const NetworkLink&) = delete;
    NetworkLink& operator=(const NetworkLink&) = delete;

    // Waits for the other computer, as the signed-in account local_id.
    // Throws ValidationError when the port cannot be used.
    void listen(std::uint16_t port, int local_id);
    // Connects to the other computer, as the signed-in account local_id.
    void connect(const std::string& host, std::uint16_t port, int local_id);
    void disconnect();

    // Polls the sockets; call once a frame. Never waits.
    void update();

    State state() const;
    const std::string& status() const;  // one line for the screen
    int local_id() const;
    int remote_id() const;               // 0 until the hello arrived
    std::uint16_t port() const;
    static Array<std::string> local_addresses();

    void on_event(const AppEvent& event) override;

private:
    void send_frame(const Array<std::string>& fields);
    void handle_frame(const std::string& payload);
    void flush_out();
    void lost(const std::string& why);
    void send_waiting_messages();

    UserManager& users_;
    ChatManager& chats_;
    EventBus& events_;
    TcpSocket listener_;  // owned: waits for the other computer
    TcpSocket peer_;      // owned: the connection itself
    State state_;
    std::string status_;
    std::string in_;      // bytes received, not yet a whole frame
    std::string out_;     // bytes not yet sent
    std::uint16_t port_;
    int local_id_;
    int remote_id_;
    bool started_;        // the socket library is running
    std::set<int> received_ids_;  // the other side's message Ids already taken (no doubles)
};
