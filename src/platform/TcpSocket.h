#pragma once

#include "core/Array.h"

#include <cstdint>
#include <string>

// A non-blocking TCP socket (B2, messages between two computers), wrapping
// Winsock on Windows and BSD sockets elsewhere. Non-blocking means no call
// ever waits: the program polls once a frame, so the window never freezes
// while a connection is made or a message arrives.
//
// Ownership: a TcpSocket owns its operating-system handle and closes it in
// the destructor. It cannot be copied (two owners would close one handle
// twice); it can be moved.
class TcpSocket {
public:
    enum class ConnectState { Pending, Connected, Failed };

    // Starts and stops the socket library (Winsock). Call once each.
    static bool startup();
    static void cleanup();

    TcpSocket();
    ~TcpSocket();
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;
    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    bool is_open() const;
    void close();

    // Server side: listen on every network card. Returns false when the port
    // is taken or the firewall refused.
    bool listen(std::uint16_t port);
    // A waiting connection, or a closed socket when there is none yet.
    TcpSocket accept();

    // Client side: starts connecting to an IPv4 address or host name.
    bool connect(const std::string& host, std::uint16_t port);
    ConnectState connect_state();

    // Sends what it can; returns how many bytes went, or -1 when the
    // connection broke.
    int send(const std::string& bytes);
    // Appends whatever has arrived to `into`. Returns false when the other
    // side closed the connection or it broke.
    bool receive(std::string& into);

    std::string peer_address() const;
    // The IPv4 addresses of this computer, to tell the other person.
    static Array<std::string> local_addresses();

private:
    explicit TcpSocket(std::uintptr_t handle);
    bool make_non_blocking();

    std::uintptr_t handle_;  // the OS socket; kInvalid when closed
    static const std::uintptr_t kInvalid;
};
