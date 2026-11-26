#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 6: gain 1 gold per Trade district, plus 1 flat extra gold.
class MerchantAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
