#pragma once

#include <vector>

#include "abilities/AbilityRegistry.hpp"
#include "core/GameData.hpp"
#include "core/GameState.hpp"
#include "core/IPlayerStrategy.hpp"
#include "systems/CharacterSelectionSystem.hpp"

namespace citadels::systems {

// Drives one full round: CHARACTER_SELECTION -> the ascending-rank PLAYER_TURN loop ->
// ROUND_COMPLETION -> GAME_END_CHECK (docs/GAME_FLOW.md). This is the only system that
// *sequences* the others (ResourceManager/ConstructionManager/AbilityRegistry) - it
// never implements a rule itself, it only calls them in the fixed sub-order and
// publishes the Events those systems don't already publish themselves.
//
// `runCharacterSelection()` and `runTurnLoop()` are exposed separately from the
// convenience `runRound()` so tests (and any future caller that wants to pause between
// phases) can drive the ascending-rank loop directly against a hand-built GameState
// without going through the random character draft.
class TurnManager {
public:
    TurnManager(const core::RulesConfig& rules, const core::CharacterCatalog& characters,
                const core::DistrictCatalog& districts, const std::vector<std::string>& characterCast,
                const abilities::AbilityRegistry& abilities, CharacterSelectionSystem& selection);

    // Full round: resets round-scoped state, drafts characters, runs every slot in
    // ascending rank order, then leaves `state.phase` at RoundStart (ready for the next
    // call) or GameEnd if this round's construction reached the completion size.
    void runRound(core::GameState& state, std::vector<core::IPlayerStrategy*>& providers);

    // Drives CHARACTER_SELECTION to completion, asking `providers[currentPickingPlayer]`
    // for each pick. Does not touch round-scoped pending state (callers running a full
    // round should call resetRoundScopedState() first via runRound(), which does this).
    void runCharacterSelection(core::GameState& state, std::vector<core::IPlayerStrategy*>& providers);

    // Assumes every player's `slots` are already populated (either by
    // runCharacterSelection() or set directly by a test). Builds the turn order and
    // runs PLAYER_TURN for every slot in ascending rank order, then RoundCompletion ->
    // GameEndCheck.
    void runTurnLoop(core::GameState& state, std::vector<core::IPlayerStrategy*>& providers);

    static void resetRoundScopedState(core::GameState& state);

private:
    const core::RulesConfig& rules_;
    const core::CharacterCatalog& characters_;
    const core::DistrictCatalog& districts_;
    const std::vector<std::string>& characterCast_;
    const abilities::AbilityRegistry& abilities_;
    CharacterSelectionSystem& selection_;

    void buildTurnOrder(core::GameState& state) const;
    void runSlot(core::GameState& state, std::vector<core::IPlayerStrategy*>& providers,
                 std::vector<core::IDecisionProvider*>& decisionProviders,
                 const core::TurnOrderEntry& entry) const;
    void runResourceCollection(core::GameState& state, std::vector<core::IPlayerStrategy*>& providers,
                                int playerIndex, int slotIndex) const;
    void runConstruction(core::GameState& state, std::vector<core::IPlayerStrategy*>& providers,
                          int playerIndex, int slotIndex) const;
    void checkGameEndTrigger(core::GameState& state, int playerIndex) const;
};

} // namespace citadels::systems
