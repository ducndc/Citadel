#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 8: gain 1 gold per Military district; may destroy one district anywhere (not
// in a completed city, not belonging to a Bishop-protected player) by paying 1 gold
// fewer than its cost.
class WarlordAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
