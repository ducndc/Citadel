#pragma once

#include <nlohmann/json.hpp>

#include "core/Decision.hpp"
#include "core/GameView.hpp"
#include "models/DistrictCard.hpp"
#include "models/Player.hpp"

// JSON (de)serialization for the handful of types that cross the wire between a
// LAN server and its clients: a GameView and a DecisionRequest going out, a
// DecisionOption/Decision coming back. Deliberately kept out of core/models
// themselves (which already depend on nlohmann::json for config loading, but
// have no reason to know about the wire format) so the engine stays free of any
// networking concern - see net/NetworkPlayerStrategy.hpp for where this is used.
namespace citadels::net {

nlohmann::json toJson(const models::DistrictCard& card);
models::DistrictCard districtCardFromJson(const nlohmann::json& j);

nlohmann::json toJson(const core::PublicDistrictInfo& info);
core::PublicDistrictInfo publicDistrictInfoFromJson(const nlohmann::json& j);

nlohmann::json toJson(const models::CharacterSlot& slot);
models::CharacterSlot characterSlotFromJson(const nlohmann::json& j);

nlohmann::json toJson(const core::PublicPlayerInfo& info);
core::PublicPlayerInfo publicPlayerInfoFromJson(const nlohmann::json& j);

nlohmann::json toJson(const core::GameView& view);
core::GameView gameViewFromJson(const nlohmann::json& j);

nlohmann::json toJson(const core::DecisionOption& option);
core::DecisionOption decisionOptionFromJson(const nlohmann::json& j);

nlohmann::json toJson(const core::DecisionRequest& request);
core::DecisionRequest decisionRequestFromJson(const nlohmann::json& j);

nlohmann::json toJson(const core::Decision& decision);
core::Decision decisionFromJson(const nlohmann::json& j);

} // namespace citadels::net
