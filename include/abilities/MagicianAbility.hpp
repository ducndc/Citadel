#pragma once

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Rank 3: either swap your entire hand with another player's, or discard any number
// of cards to draw that many replacements from the deck.
class MagicianAbility : public ICharacterAbility {
public:
    void resolve(AbilityContext& ctx) override;
};

} // namespace citadels::abilities
