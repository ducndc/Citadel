#pragma once

#include <optional>
#include <string>

#include "models/DistrictType.hpp"

namespace citadels::models {

// A single physical district card instance. Basic districts have many instances
// sharing the same `name`; each is still a distinct object so per-instance state
// (beautified, tucked cards under the Museum) is possible without a side table.
struct DistrictCard {
    int instanceId = 0;
    std::string name;
    DistrictType type = DistrictType::Noble;
    int buildCost = 0;
    bool isUnique = false;
    std::string uniqueId;   // e.g. "dragon_gate"; empty for basic districts
    std::string effectKey;  // empty for basic districts

    // Mutable per-instance state, only meaningful once built into a city.
    bool beautified = false;     // Artist: cost/score permanently +1 (applied once)
    int tuckedCards = 0;         // Museum: cards tucked underneath
    bool builtThisTurn = false;  // used by Alchemist end-of-turn refund bookkeeping

    // School of Magic / Haunted Quarter: player-chosen type for income/scoring
    // purposes. Unset means "count as this card's own printed type" (Unique, for
    // both of those cards), which is always a legal choice.
    std::optional<DistrictType> chosenTypeOverride;

    bool isBuilt = false;
};

} // namespace citadels::models
