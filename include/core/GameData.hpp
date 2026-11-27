#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "core/Language.hpp"
#include "models/CharacterCard.hpp"
#include "models/DistrictType.hpp"

namespace citadels::core {

struct SelectionPhaseEntry {
    int faceUp = 0;
    int faceDown = 0;
    std::string specialRule;  // empty, or e.g. "sevenPlayer"
};

struct RulesConfig {
    int minPlayers = 2;
    int maxPlayers = 8;
    int startingGold = 2;
    int startingHandSize = 4;
    int goldActionAmount = 2;
    int drawCount = 2;
    int drawKeepCount = 1;
    int buildLimitPerTurn = 1;

    int completionSize4to8 = 7;
    int completionSize2to3 = 8;

    int diversityBonus = 3;
    std::vector<models::DistrictType> diversityTypes;

    int completionBonusFirst = 4;
    int completionBonusOther = 2;

    bool rank4NeverFaceUpDiscard = true;
    std::map<int, SelectionPhaseEntry> eightCharacterTable;  // key: player count
    std::map<int, SelectionPhaseEntry> nineCharacterTable;

    std::vector<int> rank9MandatoryPlayerCounts;
    std::vector<int> rank9OptionalPlayerCounts;

    int queenMinPlayers = 5;
    std::vector<int> emperorNotUsableWithPlayerCounts;

    std::vector<std::string> defaultCharacterCast;
    std::vector<std::string> defaultUniqueDistrictCast;

    nlohmann::json raw;  // full document, for anything not hoisted above (presets, etc.)

    const SelectionPhaseEntry& selectionEntry(int playerCount, bool nineCharacters) const;
    int cityCompletionSize(int playerCount) const {
        return playerCount <= 3 ? completionSize2to3 : completionSize4to8;
    }
};

struct DistrictDef {
    std::string id;    // empty for basic districts (identified by name instead)
    std::string name;
    models::DistrictType type = models::DistrictType::Noble;
    int cost = 0;
    bool isUnique = false;
    std::string effectKey;
    int count = 1;  // number of physical copies (basic districts only; unique = 1)
    bool cannotBeBuilt = false;
    nlohmann::json raw;
};

class CharacterCatalog {
public:
    void add(models::CharacterDef def) { byId_[def.id] = std::move(def); }

    const models::CharacterDef* find(const std::string& id) const {
        auto it = byId_.find(id);
        return it == byId_.end() ? nullptr : &it->second;
    }

    std::vector<const models::CharacterDef*> byRank(int rank) const {
        std::vector<const models::CharacterDef*> result;
        for (const auto& [id, def] : byId_) {
            if (def.rank == rank) result.push_back(&def);
        }
        return result;
    }

    std::vector<std::string> allIds() const {
        std::vector<std::string> ids;
        ids.reserve(byId_.size());
        for (const auto& [id, def] : byId_) ids.push_back(id);
        return ids;
    }

    std::size_t size() const { return byId_.size(); }

private:
    std::map<std::string, models::CharacterDef> byId_;
};

class DistrictCatalog {
public:
    std::vector<DistrictDef> basic;
    std::vector<DistrictDef> unique;

    const DistrictDef* findUnique(const std::string& id) const {
        for (const auto& d : unique) {
            if (d.id == id) return &d;
        }
        return nullptr;
    }
};

struct GameData {
    RulesConfig rules;
    CharacterCatalog characters;
    DistrictCatalog districts;

    // `language` selects which translation of each character's/district's `name`
    // (and a character's `summary`) gets hoisted into CharacterDef/DistrictDef -
    // falling back to the English field whenever a translated one is missing, so
    // a partially-translated config never fails to load. `raw` always keeps the
    // full JSON entry (every language's fields included) regardless of `language`.
    static GameData loadFromDirectory(const std::string& configDir, Language language = Language::English);
};

} // namespace citadels::core
