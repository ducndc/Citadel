#pragma once

#include <string>
#include <vector>

#include "core/GameData.hpp"
#include "core/GameState.hpp"

namespace citadels::systems {

struct PlayerScoreBreakdown {
    int playerId = 0;
    std::string playerName;
    int baseScore = 0;
    int diversityBonus = 0;
    int completionBonus = 0;
    int uniqueDistrictBonus = 0;
    int total = 0;
    int highestRevealedRank = 0;  // for tie-breaking
};

// Pure function over GameState - no mutation, fully unit-testable in isolation from
// turn flow. Implements §8: base cost + diversity(+3) + completion(+4/+2) + per-card
// unique district end-game effects, with highest-revealed-rank tie-break.
class ScoringManager {
public:
    ScoringManager(const core::RulesConfig& rules, const core::CharacterCatalog& characters)
        : rules_(rules), characters_(characters) {}

    std::vector<PlayerScoreBreakdown> score(const core::GameState& state) const;

    // Returns the index into `scores` of the winner, applying the tie-break rule.
    static std::size_t determineWinner(const std::vector<PlayerScoreBreakdown>& scores);

private:
    const core::RulesConfig& rules_;
    const core::CharacterCatalog& characters_;
};

} // namespace citadels::systems
