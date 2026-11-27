#pragma once

#include <nlohmann/json.hpp>

#include "core/IPlayerStrategy.hpp"
#include "net/Socket.hpp"

namespace citadels::net {

// Server-side IPlayerStrategy for one connected LAN client. Every decision is
// serialized to JSON and sent down that player's own socket, then blocks for
// their reply - Game/TurnManager call this exactly like any local strategy and
// never know a network is involved. Throws std::runtime_error if the connection
// drops mid-call; the server's run loop is expected to catch that and end the
// game rather than let the engine proceed with a player it can no longer reach.
class NetworkPlayerStrategy : public core::IPlayerStrategy {
public:
    explicit NetworkPlayerStrategy(TcpConnection& connection);

    std::string chooseCharacter(const core::GameView& view, const std::vector<std::string>& offered) override;
    core::Action chooseAction(const core::GameView& view) override;
    core::Decision decide(const core::GameView& view, const core::DecisionRequest& request) override;
    // Blocks for a short acknowledgement reply, same as every other call here -
    // this keeps a LAN game's pacing consistent with the hotseat CLI (which
    // waits on Enter before moving on), rather than racing ahead the instant the
    // notice is sent.
    void notify(const core::GameView& view, core::NoticeKind kind, int amount) override;

private:
    TcpConnection& connection_;

    nlohmann::json sendAndAwaitReply(const nlohmann::json& message);
};

} // namespace citadels::net
