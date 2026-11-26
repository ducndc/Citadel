#pragma once

#include <string>

#include <nlohmann/json.hpp>

namespace citadels::models {

// Static catalog entry for one of the 27 characters, loaded from config/characters.json.
// Common fields are hoisted for convenience; character-specific parameters (flat
// bonuses, targeting restrictions, etc.) are read from `raw` by the corresponding
// ICharacterAbility implementation so adding a new character never requires widening
// this struct.
struct CharacterDef {
    std::string id;
    int rank = 0;
    std::string name;
    std::string summary;
    std::string timing;      // "duringOwnTurn" | "afterResourceGathering" | "anytime" | "endOfTurn" | "passive"
    std::string usageLimit;  // "oncePerTurn" | "passiveIncome" | "passive"
    nlohmann::json raw;      // full JSON entry, for ability-specific params
};

} // namespace citadels::models
