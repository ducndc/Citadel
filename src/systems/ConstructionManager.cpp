#include "systems/ConstructionManager.hpp"

namespace citadels::systems {

using core::GameState;
using core::VoidResult;

int ConstructionManager::effectiveBuildLimit(const models::CharacterSlot& slot,
                                              const core::RulesConfig& rules) {
    return slot.buildLimitOverride >= 0 ? slot.buildLimitOverride : rules.buildLimitPerTurn;
}

VoidResult<BuildError> ConstructionManager::buildFromHand(GameState& state, int playerIndex,
                                                           int slotIndex, std::size_t handIndex,
                                                           const core::RulesConfig& rules,
                                                           int payGoldOverride, bool allowDuplicate,
                                                           bool exemptFromBuildLimit) {
    auto& player = state.player(playerIndex);
    auto& slot = player.slots[static_cast<std::size_t>(slotIndex)];

    if (handIndex >= player.hand.size()) {
        return VoidResult<BuildError>::fail(BuildError::InvalidHandIndex);
    }

    const auto& card = player.hand[handIndex];

    if (!exemptFromBuildLimit && slot.buildsThisTurn >= effectiveBuildLimit(slot, rules)) {
        return VoidResult<BuildError>::fail(BuildError::BuildLimitReached);
    }
    if (!allowDuplicate && player.city.hasDistrictNamed(card.name)) {
        return VoidResult<BuildError>::fail(BuildError::DuplicateDistrict);
    }

    int cost = payGoldOverride >= 0 ? payGoldOverride : card.buildCost;
    if (player.gold < cost) {
        return VoidResult<BuildError>::fail(BuildError::InsufficientGold);
    }

    models::DistrictCard built = card;
    player.hand.erase(player.hand.begin() + static_cast<long>(handIndex));
    player.gold -= cost;
    built.isBuilt = true;
    built.builtThisTurn = true;
    player.city.addDistrict(built);

    if (!exemptFromBuildLimit) {
        slot.buildsThisTurn += 1;
    }

    state.eventBus.publish(core::DistrictBuiltEvent{
        playerIndex, built.instanceId, built.name, built.effectKey, cost, payGoldOverride != 0
    });

    return VoidResult<BuildError>::ok();
}

} // namespace citadels::systems
