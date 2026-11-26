#include "abilities/MerchantAbility.hpp"

namespace citadels::abilities {

void MerchantAbility::resolve(AbilityContext& ctx) {
    auto& me = ctx.actingPlayer();
    me.gold += me.city.countByType(models::DistrictType::Trade, resolveEffectiveType);
    me.gold += 1;
}

} // namespace citadels::abilities
