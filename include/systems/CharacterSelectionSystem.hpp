#pragma once

#include <string>
#include <vector>

#include "core/GameData.hpp"
#include "core/GameState.hpp"

namespace citadels::systems {

// Implements the full §3 character draft procedure for every supported player count
// (4-8 standard, 2-player, 3-player), including the rank-4 face-up exception and the
// 7-player (and 9-character 8-player) special rule. Driven one pick at a time so the
// caller can ask a human or AI strategy for each decision in between.
class CharacterSelectionSystem {
public:
    explicit CharacterSelectionSystem(const core::RulesConfig& rules,
                                       const core::CharacterCatalog& characters);

    // Starts a new round's selection. `characterCast` is the full set of ids in play
    // (8 or 9); `crownHolderIndex`/`playerCount` determine turn order.
    void begin(core::GameState& state, const std::vector<std::string>& characterCast,
               int playerCount, int crownHolderIndex) const;

    // The ids currently offered to state.selection.currentPickingPlayer().
    const std::vector<std::string>& currentOffer(const core::GameState& state) const;

    int currentPickingPlayerIndex(const core::GameState& state) const;

    // Records the current picking player's choice and advances state. `chosenId` must
    // be present in currentOffer(state).
    void pick(core::GameState& state, const std::string& chosenId) const;

    bool isComplete(const core::GameState& state) const { return state.selection.isComplete(); }

private:
    const core::RulesConfig& rules_;
    const core::CharacterCatalog& characters_;

    void beginStandard(core::GameState& state, const std::vector<std::string>& cast,
                        int playerCount, int crownHolderIndex) const;
    void beginTwoPlayer(core::GameState& state, const std::vector<std::string>& cast,
                         int crownHolderIndex) const;
    void beginThreePlayer(core::GameState& state, const std::vector<std::string>& cast,
                           int crownHolderIndex) const;

    void finalizeIfComplete(core::GameState& state) const;
};

} // namespace citadels::systems
