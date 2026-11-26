#include "abilities/KingAbility.hpp"

namespace citadels::abilities {

void KingAbility::resolve(AbilityContext& ctx) {
    auto& me = ctx.actingPlayer();
    me.gold += me.city.countByType(models::DistrictType::Noble, resolveEffectiveType);
    ctx.state.crownHolderIndex = ctx.playerIndex;
}

} // namespace citadels::abilities
