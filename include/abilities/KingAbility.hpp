#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 4: gain 1 gold per Noble district; must take the crown.
class KingAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
