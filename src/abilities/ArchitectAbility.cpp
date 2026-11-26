#include "abilities/ArchitectAbility.hpp"

namespace citadels::abilities {

void ArchitectAbility::resolve(AbilityContext& ctx) {
    auto& me = ctx.actingPlayer();
    auto drawn = ctx.state.districtDeck.draw(2);
    for (auto& card : drawn) me.hand.push_back(card);
    ctx.actingSlot().buildLimitOverride = 3;
}

} // namespace citadels::abilities
