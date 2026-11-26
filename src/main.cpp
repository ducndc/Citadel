#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "cli/ConsoleUI.hpp"
#include "cli/InputHandler.hpp"
#include "core/Game.hpp"
#include "core/GameData.hpp"

using namespace citadels;

namespace {

void printFinalScores(const core::Game& game) {
    cli::clearScreen();
    std::cout << "========================================\n";
    std::cout << "              FINAL SCORES\n";
    std::cout << "========================================\n\n";

    auto scores = game.currentScores();
    std::size_t winner = game.winnerIndex();
    for (std::size_t i = 0; i < scores.size(); ++i) {
        const auto& s = scores[i];
        std::cout << (i == winner ? "* " : "  ") << s.playerName << "\n";
        std::cout << "    Base: " << s.baseScore << "  Diversity: " << s.diversityBonus
                   << "  Completion: " << s.completionBonus << "  Unique: " << s.uniqueDistrictBonus
                   << "  -> Total: " << s.total << "\n\n";
    }
    std::cout << "Congratulations, " << scores[winner].playerName << "!\n";
}

} // namespace

int main() {
    std::cout << "========================================\n";
    std::cout << "        CITADELS - REVISED EDITION\n";
    std::cout << "========================================\n\n";
    std::cout << "This is a local hotseat game: players take turns at the same\n";
    std::cout << "keyboard, and the screen is cleared between turns so nobody\n";
    std::cout << "sees another player's hand or secret character.\n\n";

    core::GameData data;
    try {
        data = core::GameData::loadFromDirectory(CITADELS_CONFIG_DIR);
    } catch (const std::exception& e) {
        std::cerr << "Failed to load game data from " << CITADELS_CONFIG_DIR << ": " << e.what() << "\n";
        return 1;
    }

    int playerCount = cli::readMenuChoice(
        "How many players? (" + std::to_string(data.rules.minPlayers) + "-" +
            std::to_string(data.rules.maxPlayers) + "): ",
        data.rules.minPlayers, data.rules.maxPlayers);

    core::GameConfig config;
    config.characterCast = data.rules.defaultCharacterCast;
    config.uniqueDistrictCast = data.rules.defaultUniqueDistrictCast;

    cli::HotseatSession session;
    std::vector<std::unique_ptr<cli::ConsoleStrategy>> strategies;
    strategies.reserve(static_cast<std::size_t>(playerCount));

    for (int i = 0; i < playerCount; ++i) {
        std::string name = cli::readLine("Player " + std::to_string(i + 1) + " name: ");
        if (name.empty()) name = "Player " + std::to_string(i + 1);

        core::PlayerConfig pc;
        pc.name = name;
        pc.isHuman = true;
        config.players.push_back(pc);

        strategies.push_back(std::make_unique<cli::ConsoleStrategy>(i, name, session, data.characters));
    }

    std::vector<core::IPlayerStrategy*> strategyPtrs;
    strategyPtrs.reserve(strategies.size());
    for (auto& s : strategies) strategyPtrs.push_back(s.get());

    std::unique_ptr<core::Game> game;
    auto created = core::Game::create(config, data, strategyPtrs, game);
    if (!created) {
        std::cerr << "\nCould not start the game: the configuration was rejected.\n";
        return 1;
    }

    while (!game->isGameOver()) {
        game->runRound();

        cli::clearScreen();
        std::cout << "========================================\n";
        std::cout << "  Round " << game->state().roundNumber << " complete.\n";
        std::cout << "========================================\n\n";
        for (const auto& p : game->state().players) {
            std::cout << "  " << p.name << " | Gold: " << p.gold << " | Districts: " << p.city.size() << "\n";
        }
        if (!game->isGameOver()) {
            std::cout << "\nPress Enter to begin the next round...";
            std::cin.get();
        }
    }

    printFinalScores(*game);
    return 0;
}
