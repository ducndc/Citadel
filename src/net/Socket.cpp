#include "net/Socket.hpp"

#include <cstring>

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace citadels::net {

TcpConnection::~TcpConnection() { close(); }

TcpConnection::TcpConnection(TcpConnection&& other) noexcept
    : fd_(other.fd_), recvBuffer_(std::move(other.recvBuffer_)) {
    other.fd_ = -1;
}

TcpConnection& TcpConnection::operator=(TcpConnection&& other) noexcept {
    if (this != &other) {
        close();
        fd_ = other.fd_;
        recvBuffer_ = std::move(other.recvBuffer_);
        other.fd_ = -1;
    }
    return *this;
}

void TcpConnection::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

std::optional<TcpConnection> TcpConnection::connectTo(const std::string& host, int port) {
    struct addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* result = nullptr;
    const std::string portStr = std::to_string(port);
    if (getaddrinfo(host.c_str(), portStr.c_str(), &hints, &result) != 0) {
        return std::nullopt;
    }

    int fd = -1;
    for (struct addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) break;
        ::close(fd);
        fd = -1;
    }
    freeaddrinfo(result);

    if (fd < 0) return std::nullopt;
    return TcpConnection(fd);
}

bool TcpConnection::sendLine(const std::string& line) {
    if (fd_ < 0) return false;
    std::string payload = line + "\n";
    std::size_t sent = 0;
    while (sent < payload.size()) {
        ssize_t n = send(fd_, payload.data() + sent, payload.size() - sent, 0);
        if (n <= 0) {
            close();
            return false;
        }
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

std::optional<std::string> TcpConnection::recvLine() {
    while (true) {
        auto pos = recvBuffer_.find('\n');
        if (pos != std::string::npos) {
            std::string line = recvBuffer_.substr(0, pos);
            recvBuffer_.erase(0, pos + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            return line;
        }
        if (fd_ < 0) return std::nullopt;

        char buf[4096];
        ssize_t n = recv(fd_, buf, sizeof(buf), 0);
        if (n <= 0) {
            close();
            return std::nullopt;
        }
        recvBuffer_.append(buf, static_cast<std::size_t>(n));
    }
}

TcpListener::~TcpListener() { close(); }

void TcpListener::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

bool TcpListener::listenOn(int port) {
    fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (fd_ < 0) return false;

    int reuse = 1;
    setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(fd_, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        close();
        return false;
    }
    if (listen(fd_, 16) != 0) {
        close();
        return false;
    }
    return true;
}

std::optional<TcpConnection> TcpListener::accept() {
    if (fd_ < 0) return std::nullopt;
    int clientFd = ::accept(fd_, nullptr, nullptr);
    if (clientFd < 0) return std::nullopt;
    return TcpConnection(clientFd);
}

} // namespace citadels::net
