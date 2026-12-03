#include "platform/TcpSocket.h"

#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using NativeSocket = SOCKET;
using SockLen = int;
const std::uintptr_t TcpSocket::kInvalid = static_cast<std::uintptr_t>(INVALID_SOCKET);
namespace {
int last_error() { return WSAGetLastError(); }
bool would_block(int error) { return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS; }
void close_native(NativeSocket s) { closesocket(s); }
} // namespace
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using NativeSocket = int;
using SockLen = socklen_t;
const std::uintptr_t TcpSocket::kInvalid = static_cast<std::uintptr_t>(-1);
namespace {
int last_error() { return errno; }
bool would_block(int error) { return error == EWOULDBLOCK || error == EAGAIN || error == EINPROGRESS; }
void close_native(NativeSocket s) { ::close(s); }
} // namespace
#endif

namespace {
NativeSocket native(std::uintptr_t handle) { return static_cast<NativeSocket>(handle); }
} // namespace

bool TcpSocket::startup() {
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data) == 0;
#else
    return true;
#endif
}

void TcpSocket::cleanup() {
#ifdef _WIN32
    WSACleanup();
#endif
}

TcpSocket::TcpSocket() : handle_(kInvalid) {}
TcpSocket::TcpSocket(std::uintptr_t handle) : handle_(handle) {}
TcpSocket::~TcpSocket() { close(); }

TcpSocket::TcpSocket(TcpSocket&& other) noexcept : handle_(other.handle_) { other.handle_ = kInvalid; }

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        handle_ = other.handle_;
        other.handle_ = kInvalid;
    }
    return *this;
}

bool TcpSocket::is_open() const { return handle_ != kInvalid; }

void TcpSocket::close() {
    if (is_open()) {
        close_native(native(handle_));
        handle_ = kInvalid;
    }
}

bool TcpSocket::make_non_blocking() {
#ifdef _WIN32
    u_long on = 1;
    return ioctlsocket(native(handle_), FIONBIO, &on) == 0;
#else
    const int flags = fcntl(native(handle_), F_GETFL, 0);
    return flags >= 0 && fcntl(native(handle_), F_SETFL, flags | O_NONBLOCK) == 0;
#endif
}

bool TcpSocket::listen(std::uint16_t port) {
    close();
    handle_ = static_cast<std::uintptr_t>(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!is_open()) {
        return false;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);
    if (::bind(native(handle_), reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        ::listen(native(handle_), 1) != 0 || !make_non_blocking()) {
        close();
        return false;
    }
    return true;
}

TcpSocket TcpSocket::accept() {
    if (!is_open()) {
        return TcpSocket();
    }
    const NativeSocket client = ::accept(native(handle_), nullptr, nullptr);
    if (static_cast<std::uintptr_t>(client) == kInvalid) {
        return TcpSocket();  // nobody is waiting
    }
    TcpSocket socket(static_cast<std::uintptr_t>(client));
    socket.make_non_blocking();
    return socket;
}

bool TcpSocket::connect(const std::string& host, std::uint16_t port) {
    close();
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    if (::getaddrinfo(host.c_str(), nullptr, &hints, &found) != 0 || found == nullptr) {
        return false;
    }
    sockaddr_in address{};
    std::memcpy(&address, found->ai_addr, sizeof(address));
    ::freeaddrinfo(found);
    address.sin_port = htons(port);

    handle_ = static_cast<std::uintptr_t>(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!is_open() || !make_non_blocking()) {
        close();
        return false;
    }
    if (::connect(native(handle_), reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 &&
        !would_block(last_error())) {
        close();
        return false;
    }
    return true;
}

TcpSocket::ConnectState TcpSocket::connect_state() {
    if (!is_open()) {
        return ConnectState::Failed;
    }
    fd_set writable;
    fd_set failed;
    FD_ZERO(&writable);
    FD_ZERO(&failed);
    FD_SET(native(handle_), &writable);
    FD_SET(native(handle_), &failed);
    timeval no_wait{0, 0};
    const int ready = ::select(static_cast<int>(native(handle_)) + 1, nullptr, &writable, &failed, &no_wait);
    if (ready == 0) {
        return ConnectState::Pending;
    }
    int error = 0;
    SockLen length = sizeof(error);
    ::getsockopt(native(handle_), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &length);
    if (ready < 0 || FD_ISSET(native(handle_), &failed) || error != 0) {
        return ConnectState::Failed;
    }
    return ConnectState::Connected;
}

int TcpSocket::send(const std::string& bytes) {
    if (!is_open()) {
        return -1;
    }
    if (bytes.empty()) {
        return 0;
    }
#ifdef _WIN32
    const int sent = ::send(native(handle_), bytes.data(), static_cast<int>(bytes.size()), 0);
#else
    const int sent = static_cast<int>(::send(native(handle_), bytes.data(), bytes.size(), MSG_NOSIGNAL));
#endif
    if (sent < 0) {
        return would_block(last_error()) ? 0 : -1;
    }
    return sent;
}

bool TcpSocket::receive(std::string& into) {
    if (!is_open()) {
        return false;
    }
    char buffer[4096];
    for (;;) {
#ifdef _WIN32
        const int got = ::recv(native(handle_), buffer, static_cast<int>(sizeof(buffer)), 0);
#else
        const int got = static_cast<int>(::recv(native(handle_), buffer, sizeof(buffer), 0));
#endif
        if (got > 0) {
            into.append(buffer, static_cast<std::size_t>(got));
            continue;
        }
        if (got == 0) {
            return false;  // the other side closed the connection
        }
        return would_block(last_error());  // nothing more for now, or broken
    }
}

std::string TcpSocket::peer_address() const {
    if (!is_open()) {
        return std::string();
    }
    sockaddr_in address{};
    SockLen length = sizeof(address);
    if (::getpeername(native(handle_), reinterpret_cast<sockaddr*>(&address), &length) != 0) {
        return std::string();
    }
    char text[INET_ADDRSTRLEN] = {};
    ::inet_ntop(AF_INET, &address.sin_addr, text, sizeof(text));
    return text;
}

Array<std::string> TcpSocket::local_addresses() {
    Array<std::string> result;
    char name[256] = {};
    if (::gethostname(name, sizeof(name)) != 0) {
        return result;
    }
    addrinfo hints{};
    hints.ai_family = AF_INET;
    addrinfo* found = nullptr;
    if (::getaddrinfo(name, nullptr, &hints, &found) != 0) {
        return result;
    }
    for (addrinfo* entry = found; entry != nullptr; entry = entry->ai_next) {
        char text[INET_ADDRSTRLEN] = {};
        const auto* address = reinterpret_cast<const sockaddr_in*>(entry->ai_addr);
        ::inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text));
        const std::string ip = text;
        bool seen = false;
        for (const std::string& known : result) {
            seen = seen || known == ip;
        }
        if (!seen && ip.rfind("127.", 0) != 0) {
            result.push_back(ip);
        }
    }
    ::freeaddrinfo(found);
    return result;
}
