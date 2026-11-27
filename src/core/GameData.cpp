#include "core/GameData.hpp"

#include <fstream>
#include <stdexcept>

namespace citadels::core {

using nlohmann::json;

namespace {

json loadJsonFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Could not open config file: " + path);
    }
    json j;
    in >> j;
    return j;
}

SelectionPhaseEntry parseSelectionEntry(const json& j) {
    SelectionPhaseEntry entry;
    entry.faceUp = j.value("faceUp", 0);
    entry.faceDown = j.value("faceDown", 0);
    entry.specialRule = j.value("specialRule", "");
    return entry;
}

std::map<int, SelectionPhaseEntry> parseSelectionTable(const json& table) {
    std::map<int, SelectionPhaseEntry> result;
    for (auto it = table.begin(); it != table.end(); ++it) {
        int playerCount = std::stoi(it.key());
        result[playerCount] = parseSelectionEntry(it.value());
    }
    return result;
}

RulesConfig parseRules(const json& j) {
    RulesConfig rules;
    rules.raw = j;

    rules.minPlayers = j.at("playerCountRange").value("min", 2);
    rules.maxPlayers = j.at("playerCountRange").value("max", 8);
    rules.startingGold = j.value("startingGold", 2);
    rules.startingHandSize = j.value("startingHandSize", 4);

    rules.goldActionAmount = j.at("resourceActions").at("goldOption").value("amount", 2);
    rules.drawCount = j.at("resourceActions").at("cardOption").value("drawCount", 2);
    rules.drawKeepCount = j.at("resourceActions").at("cardOption").value("keepCount", 1);

    rules.buildLimitPerTurn = j.value("buildLimitPerTurn", 1);

    rules.completionSize4to8 = j.at("cityCompletionSize").value("players4to8", 7);
    rules.completionSize2to3 = j.at("cityCompletionSize").value("players2to3", 8);

    const auto& scoring = j.at("scoring");
    rules.diversityBonus = scoring.value("diversityBonus", 3);
    for (const auto& t : scoring.at("diversityRequiredTypes")) {
        rules.diversityTypes.push_back(models::districtTypeFromString(t.get<std::string>()));
    }
    rules.completionBonusFirst = scoring.value("completionBonusFirst", 4);
    rules.completionBonusOther = scoring.value("completionBonusOther", 2);

    const auto& selection = j.at("selectionPhase");
    rules.rank4NeverFaceUpDiscard = selection.value("rank4NeverFaceUpDiscard", true);
    rules.eightCharacterTable = parseSelectionTable(selection.at("eightCharacterTable"));
    rules.nineCharacterTable = parseSelectionTable(selection.at("nineCharacterTable"));

    const auto& rank9 = j.at("rank9Rule");
    rules.rank9MandatoryPlayerCounts = rank9.at("mandatoryPlayerCounts").get<std::vector<int>>();
    rules.rank9OptionalPlayerCounts = rank9.at("optionalPlayerCounts").get<std::vector<int>>();

    const auto& restrictions = j.at("characterPlayerCountRestrictions");
    rules.queenMinPlayers = restrictions.at("queen").value("minPlayers", 5);
    rules.emperorNotUsableWithPlayerCounts =
        restrictions.at("emperor").value("notUsableWithPlayerCounts", std::vector<int>{});

    const auto& customization = j.at("customization");
    rules.defaultCharacterCast = customization.at("defaultCharacterCast").get<std::vector<std::string>>();
    rules.defaultUniqueDistrictCast =
        customization.at("defaultUniqueDistrictCast").get<std::vector<std::string>>();

    return rules;
}

// Picks the `<field>_vi` translation when `language` asks for it and the config
// entry actually has one, falling back to the English `<field>` otherwise - so a
// not-yet-translated entry degrades to English instead of failing to load.
std::string localized(const json& entry, const std::string& field, Language language) {
    if (language == Language::Vietnamese) {
        auto translated = entry.find(field + "_vi");
        if (translated != entry.end() && translated->is_string()) {
            return translated->get<std::string>();
        }
    }
    return entry.value(field, std::string());
}

CharacterCatalog parseCharacters(const json& j, Language language) {
    CharacterCatalog catalog;
    for (const auto& entry : j.at("characters")) {
        models::CharacterDef def;
        def.id = entry.at("id").get<std::string>();
        def.rank = entry.at("rank").get<int>();
        def.name = localized(entry, "name", language);
        def.summary = localized(entry, "summary", language);
        def.timing = entry.value("timing", "anytime");
        def.usageLimit = entry.value("usageLimit", "oncePerTurn");
        def.raw = entry;
        catalog.add(std::move(def));
    }
    return catalog;
}

DistrictCatalog parseDistricts(const json& j, Language language) {
    DistrictCatalog catalog;
    for (const auto& entry : j.at("basicDistricts")) {
        DistrictDef def;
        def.name = localized(entry, "name", language);
        def.type = models::districtTypeFromString(entry.at("type").get<std::string>());
        def.cost = entry.at("cost").get<int>();
        def.count = entry.value("count", 1);
        def.isUnique = false;
        def.raw = entry;
        catalog.basic.push_back(std::move(def));
    }
    for (const auto& entry : j.at("uniqueDistricts")) {
        DistrictDef def;
        def.id = entry.at("id").get<std::string>();
        def.name = localized(entry, "name", language);
        def.cost = entry.at("cost").get<int>();
        def.type = models::DistrictType::Unique;
        def.isUnique = true;
        def.effectKey = entry.value("effectKey", "");
        def.cannotBeBuilt = entry.value("cannotBeBuilt", false);
        def.raw = entry;
        catalog.unique.push_back(std::move(def));
    }
    return catalog;
}

} // namespace

const SelectionPhaseEntry& RulesConfig::selectionEntry(int playerCount, bool nineCharacters) const {
    const auto& table = nineCharacters ? nineCharacterTable : eightCharacterTable;
    auto it = table.find(playerCount);
    if (it == table.end()) {
        throw std::out_of_range("No selection phase entry for player count " +
                                 std::to_string(playerCount));
    }
    return it->second;
}

GameData GameData::loadFromDirectory(const std::string& configDir, Language language) {
    GameData data;
    data.rules = parseRules(loadJsonFile(configDir + "/game_rules.json"));
    data.characters = parseCharacters(loadJsonFile(configDir + "/characters.json"), language);
    data.districts = parseDistricts(loadJsonFile(configDir + "/districts.json"), language);
    return data;
}

} // namespace citadels::core
