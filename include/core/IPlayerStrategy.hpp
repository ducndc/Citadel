#pragma once

#include <string>
#include <vector>

#include "core/Decision.hpp"
#include "core/GameView.hpp"

namespace citadels::core {

enum class Action { CollectGold, DrawCards };

// The single interface every player-controlling entity implements: the human-backed
// CLI prompt and every AI difficulty tier. Defined in `core` (not `ai`) because the
// engine's own orchestration (TurnManager, abilities) must call into it without the
// systems/abilities layers depending on the ai layer - only concrete implementations
// live in `ai`/`cli`. Every method receives a `GameView`, never a raw `GameState&`.
//
// Inherits IDecisionProvider (rather than redeclaring `decide()`) so engine code that
// only needs ability-style decisions (AbilityContext::providers) can hold the same
// instances through the narrower interface without a separate adapter object.
class IPlayerStrategy : public IDecisionProvider {
public:
    virtual std::string chooseCharacter(const GameView& view,
                                         const std::vector<std::string>& offered) = 0;

    virtual Action chooseAction(const GameView& view) = 0;
};

} // namespace citadels::core
