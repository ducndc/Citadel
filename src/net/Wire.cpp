#include "net/Wire.hpp"

#include "models/DistrictType.hpp"

namespace citadels::net {

using nlohmann::json;

json toJson(const models::DistrictCard& card) {
    json j;
    j["instanceId"] = card.instanceId;
    j["name"] = card.name;
    j["type"] = models::toString(card.type);
    j["buildCost"] = card.buildCost;
    j["isUnique"] = card.isUnique;
    j["uniqueId"] = card.uniqueId;
    j["effectKey"] = card.effectKey;
    j["beautified"] = card.beautified;
    j["tuckedCards"] = card.tuckedCards;
    j["builtThisTurn"] = card.builtThisTurn;
    j["chosenTypeOverride"] = card.chosenTypeOverride ? json(models::toString(*card.chosenTypeOverride)) : json(nullptr);
    j["isBuilt"] = card.isBuilt;
    return j;
}

models::DistrictCard districtCardFromJson(const json& j) {
    models::DistrictCard card;
    card.instanceId = j.value("instanceId", 0);
    card.name = j.value("name", "");
    card.type = models::districtTypeFromString(j.value("type", "Noble"));
    card.buildCost = j.value("buildCost", 0);
    card.isUnique = j.value("isUnique", false);
    card.uniqueId = j.value("uniqueId", "");
    card.effectKey = j.value("effectKey", "");
    card.beautified = j.value("beautified", false);
    card.tuckedCards = j.value("tuckedCards", 0);
    card.builtThisTurn = j.value("builtThisTurn", false);
    if (j.contains("chosenTypeOverride") && !j.at("chosenTypeOverride").is_null()) {
        card.chosenTypeOverride = models::districtTypeFromString(j.at("chosenTypeOverride").get<std::string>());
    }
    card.isBuilt = j.value("isBuilt", false);
    return card;
}

json toJson(const core::PublicDistrictInfo& info) {
    json j;
    j["name"] = info.name;
    j["type"] = models::toString(info.type);
    j["cost"] = info.cost;
    j["isUnique"] = info.isUnique;
    j["uniqueId"] = info.uniqueId;
    return j;
}

core::PublicDistrictInfo publicDistrictInfoFromJson(const json& j) {
    core::PublicDistrictInfo info;
    info.name = j.value("name", "");
    info.type = models::districtTypeFromString(j.value("type", "Noble"));
    info.cost = j.value("cost", 0);
    info.isUnique = j.value("isUnique", false);
    info.uniqueId = j.value("uniqueId", "");
    return info;
}

json toJson(const models::CharacterSlot& slot) {
    json j;
    j["characterId"] = slot.characterId;
    j["revealed"] = slot.revealed;
    j["killed"] = slot.killed;
    j["bewitched"] = slot.bewitched;
    j["resourceActionTaken"] = slot.resourceActionTaken;
    j["abilityUsed"] = slot.abilityUsed;
    j["buildsThisTurn"] = slot.buildsThisTurn;
    j["buildLimitOverride"] = slot.buildLimitOverride;
    j["unlimitedTradeDistricts"] = slot.unlimitedTradeDistricts;
    j["hasCompletedTurn"] = slot.hasCompletedTurn;
    return j;
}

models::CharacterSlot characterSlotFromJson(const json& j) {
    models::CharacterSlot slot;
    slot.characterId = j.value("characterId", "");
    slot.revealed = j.value("revealed", false);
    slot.killed = j.value("killed", false);
    slot.bewitched = j.value("bewitched", false);
    slot.resourceActionTaken = j.value("resourceActionTaken", false);
    slot.abilityUsed = j.value("abilityUsed", false);
    slot.buildsThisTurn = j.value("buildsThisTurn", 0);
    slot.buildLimitOverride = j.value("buildLimitOverride", -1);
    slot.unlimitedTradeDistricts = j.value("unlimitedTradeDistricts", false);
    slot.hasCompletedTurn = j.value("hasCompletedTurn", false);
    return slot;
}

json toJson(const core::PublicPlayerInfo& info) {
    json j;
    j["id"] = info.id;
    j["name"] = info.name;
    j["gold"] = info.gold;
    json city = json::array();
    for (const auto& d : info.city) city.push_back(toJson(d));
    j["city"] = city;
    j["handSize"] = info.handSize;
    j["revealedCharacterIds"] = info.revealedCharacterIds;
    return j;
}

core::PublicPlayerInfo publicPlayerInfoFromJson(const json& j) {
    core::PublicPlayerInfo info;
    info.id = j.value("id", 0);
    info.name = j.value("name", "");
    info.gold = j.value("gold", 0);
    for (const auto& d : j.value("city", json::array())) info.city.push_back(publicDistrictInfoFromJson(d));
    info.handSize = j.value("handSize", static_cast<std::size_t>(0));
    info.revealedCharacterIds = j.value("revealedCharacterIds", std::vector<std::string>{});
    return info;
}

json toJson(const core::GameView& view) {
    json j;
    j["viewerPlayerId"] = view.viewerPlayerId;
    j["roundNumber"] = view.roundNumber;
    j["crownHolderIndex"] = view.crownHolderIndex;
    j["districtDeckSize"] = view.districtDeckSize;

    json ownHand = json::array();
    for (const auto& c : view.ownHand) ownHand.push_back(toJson(c));
    j["ownHand"] = ownHand;

    j["ownGold"] = view.ownGold;

    json ownSlots = json::array();
    for (const auto& s : view.ownSlots) ownSlots.push_back(toJson(s));
    j["ownSlots"] = ownSlots;

    json players = json::array();
    for (const auto& p : view.players) players.push_back(toJson(p));
    j["players"] = players;

    j["faceUpDiscardedCharacters"] = view.faceUpDiscardedCharacters;
    j["currentSelectionOffer"] = view.currentSelectionOffer;
    return j;
}

core::GameView gameViewFromJson(const json& j) {
    core::GameView view;
    view.viewerPlayerId = j.value("viewerPlayerId", -1);
    view.roundNumber = j.value("roundNumber", 0);
    view.crownHolderIndex = j.value("crownHolderIndex", 0);
    view.districtDeckSize = j.value("districtDeckSize", static_cast<std::size_t>(0));

    for (const auto& c : j.value("ownHand", json::array())) view.ownHand.push_back(districtCardFromJson(c));
    view.ownGold = j.value("ownGold", 0);
    for (const auto& s : j.value("ownSlots", json::array())) view.ownSlots.push_back(characterSlotFromJson(s));
    for (const auto& p : j.value("players", json::array())) view.players.push_back(publicPlayerInfoFromJson(p));

    view.faceUpDiscardedCharacters = j.value("faceUpDiscardedCharacters", std::vector<std::string>{});
    view.currentSelectionOffer = j.value("currentSelectionOffer", std::vector<std::string>{});
    return view;
}

json toJson(const core::DecisionOption& option) {
    json j;
    j["id"] = option.id;
    j["label"] = option.label;
    return j;
}

core::DecisionOption decisionOptionFromJson(const json& j) {
    core::DecisionOption option;
    option.id = j.value("id", "");
    option.label = j.value("label", "");
    return option;
}

json toJson(const core::DecisionRequest& request) {
    json j;
    j["kind"] = static_cast<int>(request.kind);
    j["prompt"] = request.prompt;
    json options = json::array();
    for (const auto& o : request.options) options.push_back(toJson(o));
    j["options"] = options;
    j["optional"] = request.optional;
    j["allowMultiple"] = request.allowMultiple;
    return j;
}

core::DecisionRequest decisionRequestFromJson(const json& j) {
    core::DecisionRequest request;
    request.kind = static_cast<core::DecisionKind>(j.value("kind", static_cast<int>(core::DecisionKind::Custom)));
    request.prompt = j.value("prompt", "");
    for (const auto& o : j.value("options", json::array())) request.options.push_back(decisionOptionFromJson(o));
    request.optional = j.value("optional", true);
    request.allowMultiple = j.value("allowMultiple", false);
    return request;
}

json toJson(const core::Decision& decision) {
    json j;
    j["declined"] = decision.declined;
    j["chosenOptionIds"] = decision.chosenOptionIds;
    return j;
}

core::Decision decisionFromJson(const json& j) {
    core::Decision decision;
    decision.declined = j.value("declined", true);
    decision.chosenOptionIds = j.value("chosenOptionIds", std::vector<std::string>{});
    return decision;
}

} // namespace citadels::net
