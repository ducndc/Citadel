#pragma once

#include <string>
#include <vector>

#include "core/Decision.hpp"
#include "core/GameView.hpp"

namespace citadels::core {

enum class Action { CollectGold, DrawCards };

// What a one-way notify() is about. `amount` is only meaningful for Robbed (how
// much gold was taken); Killed carries no payload. Kept as a closed enum rather
// than a free-form string so every presentation layer (CLI, network, a future
// AI) builds its own localized/structured message instead of parsing English
// text - the same reasoning as DecisionRequest's `kind`.
enum class NoticeKind { Killed, Robbed };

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

    // A one-way notice with no decision attached - e.g. "you were just
    // assassinated, your turn is skipped" (Killed) or "the Thief just took your
    // gold" (Robbed). Defaulted to a no-op rather than pure virtual: an AI
    // strategy or a test fake has nothing to show and no reason to care.
    virtual void notify(const GameView& /*view*/, NoticeKind /*kind*/, int /*amount*/ = 0) {}
};

} // namespace citadels::core
