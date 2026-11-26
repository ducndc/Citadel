#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 5: gain 1 gold per Religious district. Rank-8 protection against this player's
// districts is enforced by WarlordAbility consulting GameState::protectedPlayerIndex
// (set here), not by this class reaching into the Warlord.
class BishopAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
