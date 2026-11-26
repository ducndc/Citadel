#include "abilities/AbilityRegistry.hpp"

#include "abilities/ArchitectAbility.hpp"
#include "abilities/AssassinAbility.hpp"
#include "abilities/BishopAbility.hpp"
#include "abilities/KingAbility.hpp"
#include "abilities/MagicianAbility.hpp"
#include "abilities/MerchantAbility.hpp"
#include "abilities/ThiefAbility.hpp"
#include "abilities/WarlordAbility.hpp"

namespace citadels::abilities {

AbilityRegistry::AbilityRegistry() {
    abilities_["assassin"] = std::make_unique<AssassinAbility>();
    abilities_["thief"] = std::make_unique<ThiefAbility>();
    abilities_["magician"] = std::make_unique<MagicianAbility>();
    abilities_["king"] = std::make_unique<KingAbility>();
    abilities_["bishop"] = std::make_unique<BishopAbility>();
    abilities_["merchant"] = std::make_unique<MerchantAbility>();
    abilities_["architect"] = std::make_unique<ArchitectAbility>();
    abilities_["warlord"] = std::make_unique<WarlordAbility>();
}

} // namespace citadels::abilities
