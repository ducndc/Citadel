#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 2: name a character to rob. Cannot target rank-1, the killed character, or the
// bewitched character. Gold transfer happens when the target is revealed (enforced by
// TurnManager via GameState::pendingRobbery, set here).
class ThiefAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
