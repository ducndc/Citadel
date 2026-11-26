#pragma once

#include <vector>

#include "core/Decision.hpp"
#include "core/GameData.hpp"
#include "core/GameState.hpp"
#include "core/GameView.hpp"

namespace citadels::abilities {

inline models::DistrictType resolveEffectiveType(const models::DistrictCard& card) {
    return card.chosenTypeOverride.value_or(card.type);
}

struct AbilityContext {
    core::GameState& state;
    int playerIndex;
    int slotIndex;
    const core::RulesConfig& rules;
    const core::CharacterCatalog& characters;
    const core::DistrictCatalog& districts;
    const std::vector<std::string>& characterCast;  // full 8/9-id roster for this game
    std::vector<core::IDecisionProvider*>& providers;  // indexed by playerIndex

    models::Player& actingPlayer() { return state.player(playerIndex); }
    models::CharacterSlot& actingSlot() {
        return state.player(playerIndex).slots[static_cast<std::size_t>(slotIndex)];
    }
    core::IDecisionProvider& actingProvider() { return *providers[static_cast<std::size_t>(playerIndex)]; }
    core::GameView viewFor(int viewerPlayerId) const { return core::GameView::build(state, viewerPlayerId); }

    int rankOf(const std::string& characterId) const {
        const auto* def = characters.find(characterId);
        return def ? def->rank : 0;
    }
};

class ICharacterAbility {
public:
    virtual ~ICharacterAbility() = default;
    virtual void resolve(AbilityContext& ctx) = 0;
};

} // namespace citadels::abilities
