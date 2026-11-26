#include "core/Game.hpp"

#include "systems/GameSetupSystem.hpp"

namespace citadels::core {

VoidResult<GameCreateError> Game::create(const GameConfig& config, const GameData& data,
                                          std::vector<IPlayerStrategy*> strategies,
                                          std::unique_ptr<Game>& outGame) {
    if (!systems::validateConfig(config, data)) {
        return VoidResult<GameCreateError>::fail(GameCreateError::InvalidConfig);
    }
    if (strategies.size() != static_cast<std::size_t>(config.playerCount())) {
        return VoidResult<GameCreateError>::fail(GameCreateError::StrategyCountMismatch);
    }

    outGame = std::unique_ptr<Game>(new Game(config, data, std::move(strategies)));
    return VoidResult<GameCreateError>::ok();
}

Game::Game(GameConfig config, const GameData& data, std::vector<IPlayerStrategy*> strategies)
    : config_(std::move(config)),
      data_(data),
      strategies_(std::move(strategies)),
      state_(systems::initializeGame(config_, data_)),
      abilities_(),
      selection_(data_.rules, data_.characters),
      turnManager_(data_.rules, data_.characters, data_.districts, config_.characterCast, abilities_,
                   selection_),
      scoring_(data_.rules, data_.characters) {}

void Game::runRound() {
    state_.roundNumber += 1;
    turnManager_.runRound(state_, strategies_);
}

void Game::runUntilGameEnd() {
    while (!isGameOver()) {
        runRound();
    }
}

std::vector<systems::PlayerScoreBreakdown> Game::currentScores() const { return scoring_.score(state_); }

std::size_t Game::winnerIndex() const {
    return systems::ScoringManager::determineWinner(currentScores());
}

} // namespace citadels::core
