#pragma once

#include <vector>

#include "core/Event.hpp"
#include "core/GameData.hpp"
#include "core/GameState.hpp"
#include "core/Result.hpp"
#include "models/DistrictCard.hpp"

namespace citadels::systems {

enum class ResourceError { AlreadyActedThisTurn, EmptyDeck, InvalidChoice };

class ResourceManager {
public:
    static core::VoidResult<ResourceError> collectGold(core::GameState& state, int playerIndex,
                                                         int slotIndex, const core::RulesConfig& rules,
                                                         int amountOverride = -1);

    // Draws `count` cards (defaults to rules.drawCount) face-up for the player to
    // choose from. Does not mutate slot state yet - call keepCard() with the result.
    static std::vector<models::DistrictCard> drawOptions(core::GameState& state,
                                                           const core::RulesConfig& rules,
                                                           int count = -1);

    // Keeps `drawnOptions[chosenIndex]` into the player's hand; returns the rest to
    // the bottom of the deck. `keepCount` (default rules.drawKeepCount) controls how
    // many of the drawn options are kept starting from chosenIndices (used by Library,
    // which keeps all drawn cards instead of just one).
    static core::VoidResult<ResourceError> keepCards(core::GameState& state, int playerIndex,
                                                       int slotIndex, const core::RulesConfig& rules,
                                                       std::vector<models::DistrictCard> drawnOptions,
                                                       std::vector<std::size_t> chosenIndices);
};

} // namespace citadels::systems
