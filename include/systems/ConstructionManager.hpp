#pragma once

#include <cstddef>

#include "core/GameData.hpp"
#include "core/GameState.hpp"
#include "core/Result.hpp"
#include "models/Player.hpp"

namespace citadels::systems {

enum class BuildError {
    InvalidHandIndex,
    InsufficientGold,
    DuplicateDistrict,
    BuildLimitReached,
    CannotBeBuilt,
};

class ConstructionManager {
public:
    // Builds `hand[handIndex]` into the player's city.
    // `payGoldOverride`: -1 means pay the card's printed cost; any other value pays
    //   that amount instead (used by alternate-payment unique districts in Stage 4).
    // `allowDuplicate`: bypasses the same-name restriction (Quarry/Wizard).
    // `exemptFromBuildLimit`: doesn't consume the turn's build limit (Stables; Trader
    //   additionally passes this for Trade-type cards via the player's slot flag,
    //   checked by the caller before invoking this).
    static core::VoidResult<BuildError> buildFromHand(core::GameState& state, int playerIndex,
                                                        int slotIndex, std::size_t handIndex,
                                                        const core::RulesConfig& rules,
                                                        int payGoldOverride = -1,
                                                        bool allowDuplicate = false,
                                                        bool exemptFromBuildLimit = false);

    static int effectiveBuildLimit(const models::CharacterSlot& slot, const core::RulesConfig& rules);
};

} // namespace citadels::systems
