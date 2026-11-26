#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 1: name another character to assassinate. The named character's eventual turn
// is fully skipped (resources, build, ability) and never revealed to other players.
// The actual skip is enforced by TurnManager when that rank is called, by consulting
// GameState::killedCharacterId, which this ability sets.
class AssassinAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
