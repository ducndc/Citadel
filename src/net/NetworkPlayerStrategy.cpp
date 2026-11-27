#include "net/NetworkPlayerStrategy.hpp"

#include <stdexcept>

#include "net/Wire.hpp"

namespace citadels::net {

using nlohmann::json;

NetworkPlayerStrategy::NetworkPlayerStrategy(TcpConnection& connection) : connection_(connection) {}

json NetworkPlayerStrategy::sendAndAwaitReply(const json& message) {
    if (!connection_.sendLine(message.dump())) {
        throw std::runtime_error("Connection lost while sending a request to a player.");
    }
    auto line = connection_.recvLine();
    if (!line) {
        throw std::runtime_error("Connection lost while waiting for a player's reply.");
    }
    return json::parse(*line);
}

std::string NetworkPlayerStrategy::chooseCharacter(const core::GameView& view,
                                                     const std::vector<std::string>& offered) {
    json msg;
    msg["type"] = "chooseCharacter";
    msg["view"] = toJson(view);
    msg["offered"] = offered;
    json reply = sendAndAwaitReply(msg);
    return reply.at("characterId").get<std::string>();
}

core::Action NetworkPlayerStrategy::chooseAction(const core::GameView& view) {
    json msg;
    msg["type"] = "chooseAction";
    msg["view"] = toJson(view);
    json reply = sendAndAwaitReply(msg);
    return reply.value("action", "gold") == "draw" ? core::Action::DrawCards : core::Action::CollectGold;
}

core::Decision NetworkPlayerStrategy::decide(const core::GameView& view, const core::DecisionRequest& request) {
    json msg;
    msg["type"] = "decide";
    msg["view"] = toJson(view);
    msg["request"] = toJson(request);
    json reply = sendAndAwaitReply(msg);
    return decisionFromJson(reply.at("decision"));
}

void NetworkPlayerStrategy::notify(const core::GameView& view, core::NoticeKind kind, int amount) {
    json msg;
    msg["type"] = "notify";
    msg["view"] = toJson(view);
    msg["kind"] = kind == core::NoticeKind::Killed ? "killed" : "robbed";
    msg["amount"] = amount;
    sendAndAwaitReply(msg); // reply content is just an acknowledgement, ignored
}

} // namespace citadels::net
