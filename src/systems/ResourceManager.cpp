#include "systems/ResourceManager.hpp"

#include <algorithm>

namespace citadels::systems {

using core::GameState;
using core::VoidResult;
using models::DistrictCard;

VoidResult<ResourceError> ResourceManager::collectGold(GameState& state, int playerIndex,
                                                        int slotIndex, const core::RulesConfig& rules,
                                                        int amountOverride) {
    auto& slot = state.player(playerIndex).slots[static_cast<std::size_t>(slotIndex)];
    if (slot.resourceActionTaken) {
        return VoidResult<ResourceError>::fail(ResourceError::AlreadyActedThisTurn);
    }
    int amount = amountOverride >= 0 ? amountOverride : rules.goldActionAmount;
    state.player(playerIndex).gold += amount;
    slot.resourceActionTaken = true;
    state.eventBus.publish(core::ResourceGatheredEvent{playerIndex, true});
    return VoidResult<ResourceError>::ok();
}

std::vector<DistrictCard> ResourceManager::drawOptions(GameState& state, const core::RulesConfig& rules,
                                                        int count) {
    int n = count >= 0 ? count : rules.drawCount;
    return state.districtDeck.draw(static_cast<std::size_t>(n));
}

VoidResult<ResourceError> ResourceManager::keepCards(GameState& state, int playerIndex, int slotIndex,
                                                      const core::RulesConfig& rules,
                                                      std::vector<DistrictCard> drawnOptions,
                                                      std::vector<std::size_t> chosenIndices) {
    auto& slot = state.player(playerIndex).slots[static_cast<std::size_t>(slotIndex)];
    if (slot.resourceActionTaken) {
        return VoidResult<ResourceError>::fail(ResourceError::AlreadyActedThisTurn);
    }
    for (auto idx : chosenIndices) {
        if (idx >= drawnOptions.size()) {
            return VoidResult<ResourceError>::fail(ResourceError::InvalidChoice);
        }
    }
    (void)rules;

    std::vector<bool> kept(drawnOptions.size(), false);
    for (auto idx : chosenIndices) kept[idx] = true;

    for (std::size_t i = 0; i < drawnOptions.size(); ++i) {
        if (kept[i]) {
            state.player(playerIndex).hand.push_back(drawnOptions[i]);
        } else {
            state.districtDeck.returnToBottom(drawnOptions[i]);
        }
    }

    slot.resourceActionTaken = true;
    state.eventBus.publish(core::ResourceGatheredEvent{playerIndex, false});
    return VoidResult<ResourceError>::ok();
}

} // namespace citadels::systems
