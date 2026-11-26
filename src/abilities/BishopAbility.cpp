#include "abilities/BishopAbility.hpp"

namespace citadels::abilities {

void BishopAbility::resolve(AbilityContext& ctx) {
    auto& me = ctx.actingPlayer();
    me.gold += me.city.countByType(models::DistrictType::Religious, resolveEffectiveType);
    ctx.state.rank8ProtectedPlayerIndex = ctx.playerIndex;
}

} // namespace citadels::abilities
