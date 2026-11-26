#pragma once

#include <optional>
#include <string>

namespace citadels::net {

// A single newline-delimited TCP connection. Citadels' turn structure means the
// server only ever talks to one client at a time (TurnManager calls exactly one
// IPlayerStrategy at a time - see NetworkPlayerStrategy), so a connection is just
// blocking send()/recv() wrapped around a line protocol; no threading needed.
class TcpConnection {
public:
    TcpConnection() = default;
    ~TcpConnection();
    TcpConnection(TcpConnection&& other) noexcept;
    TcpConnection& operator=(TcpConnection&& other) noexcept;
    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;

    static std::optional<TcpConnection> connectTo(const std::string& host, int port);

    // Appends '\n' and writes the whole line, looping over partial sends. false
    // means the connection is broken.
    bool sendLine(const std::string& line);

    // Blocks until a full line (without the trailing '\n') is available, or the
    // peer closes/errors - in which case this returns std::nullopt exactly once,
    // after which the connection should be treated as dead.
    std::optional<std::string> recvLine();

    bool isOpen() const { return fd_ >= 0; }
    void close();

private:
    friend class TcpListener;
    explicit TcpConnection(int fd) : fd_(fd) {}

    int fd_ = -1;
    std::string recvBuffer_;
};

class TcpListener {
public:
    TcpListener() = default;
    ~TcpListener();
    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;

    // Binds on all interfaces (0.0.0.0) so other machines on the LAN can reach it,
    // not just localhost.
    bool listenOn(int port);
    std::optional<TcpConnection> accept();
    void close();

private:
    int fd_ = -1;
};

} // namespace citadels::net
