#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "abilities/AbilityRegistry.hpp"
#include "core/GameConfig.hpp"
#include "core/GameData.hpp"
#include "core/GameState.hpp"
#include "core/GameView.hpp"
#include "core/IPlayerStrategy.hpp"
#include "core/Result.hpp"
#include "systems/CharacterSelectionSystem.hpp"
#include "systems/ScoringManager.hpp"
#include "systems/TurnManager.hpp"

namespace citadels::core {

enum class GameCreateError { InvalidConfig, StrategyCountMismatch };

// Facade: owns GameState/GameConfig/the ability registry/the systems and drives the
// FSM end to end via TurnManager. The only entry point `main.cpp` (CLI) or a
// simulation/test harness needs - nothing outside this class ever touches a system or
// ability directly. See docs/ARCHITECTURE.md §3.
class Game {
public:
    // `data` must outlive the Game (its catalogs are held by reference, matching the
    // same convention already used by CharacterSelectionSystem/ScoringManager).
    // `strategies[i]` answers decisions for player i - a human-backed CLI prompt or an
    // AI tier - and must also outlive the Game.
    static VoidResult<GameCreateError> create(const GameConfig& config, const GameData& data,
                                               std::vector<IPlayerStrategy*> strategies,
                                               std::unique_ptr<Game>& outGame);

    // Runs one full round (character selection through round completion / game-end
    // check) and leaves state().phase at RoundStart (ready for the next call) or
    // GameEnd.
    void runRound();

    // Calls runRound() until the game ends.
    void runUntilGameEnd();

    bool isGameOver() const { return state_.phase == GamePhase::GameEnd; }

    const GameState& state() const { return state_; }
    GameView viewFor(int playerId) const { return GameView::build(state_, playerId); }

    // Only meaningful once isGameOver() is true, but computable at any point (e.g. for
    // a CLI "current standings" display) since ScoringManager is a pure function of
    // GameState.
    std::vector<systems::PlayerScoreBreakdown> currentScores() const;
    std::size_t winnerIndex() const;

private:
    Game(GameConfig config, const GameData& data, std::vector<IPlayerStrategy*> strategies);

    GameConfig config_;
    const GameData& data_;
    std::vector<IPlayerStrategy*> strategies_;
    GameState state_;
    abilities::AbilityRegistry abilities_;
    systems::CharacterSelectionSystem selection_;
    systems::TurnManager turnManager_;
    systems::ScoringManager scoring_;
};

} // namespace citadels::core
