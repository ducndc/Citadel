#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "cli/ConsoleUI.hpp"
#include "cli/InputHandler.hpp"
#include "core/Game.hpp"
#include "core/GameData.hpp"
#include "net/NetworkPlayerStrategy.hpp"
#include "net/Socket.hpp"
#include "net/Wire.hpp"

using namespace citadels;

namespace {

void printFinalScoresLocal(const core::Game& game) {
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

core::GameData loadGameData() {
    return core::GameData::loadFromDirectory(CITADELS_CONFIG_DIR);
}

// A single shared keyboard: players take turns with the screen cleared and gated
// between them so nobody sees another player's hand or secret character.
int runHotseat() {
    std::cout << "========================================\n";
    std::cout << "        CITADELS - REVISED EDITION\n";
    std::cout << "========================================\n\n";
    std::cout << "This is a local hotseat game: players take turns at the same\n";
    std::cout << "keyboard, and the screen is cleared between turns so nobody\n";
    std::cout << "sees another player's hand or secret character.\n\n";

    core::GameData data;
    try {
        data = loadGameData();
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

    printFinalScoresLocal(*game);
    return 0;
}

void broadcastRoundComplete(std::vector<net::TcpConnection>& connections, const core::Game& game) {
    nlohmann::json msg;
    msg["type"] = "roundComplete";
    msg["roundNumber"] = game.state().roundNumber;
    nlohmann::json players = nlohmann::json::array();
    for (const auto& p : game.state().players) {
        nlohmann::json pj;
        pj["name"] = p.name;
        pj["gold"] = p.gold;
        pj["districts"] = p.city.size();
        players.push_back(pj);
    }
    msg["players"] = players;
    for (auto& conn : connections) conn.sendLine(msg.dump());
}

void broadcastGameOver(std::vector<net::TcpConnection>& connections, const core::Game& game) {
    nlohmann::json msg;
    msg["type"] = "gameOver";
    nlohmann::json scores = nlohmann::json::array();
    auto breakdown = game.currentScores();
    std::size_t winner = game.winnerIndex();
    for (std::size_t i = 0; i < breakdown.size(); ++i) {
        const auto& s = breakdown[i];
        nlohmann::json sj;
        sj["name"] = s.playerName;
        sj["base"] = s.baseScore;
        sj["diversity"] = s.diversityBonus;
        sj["completion"] = s.completionBonus;
        sj["unique"] = s.uniqueDistrictBonus;
        sj["total"] = s.total;
        sj["isWinner"] = (i == winner);
        scores.push_back(sj);
    }
    msg["scores"] = scores;
    for (auto& conn : connections) conn.sendLine(msg.dump());
}

// The server owns the authoritative Game and never plays itself - every seat,
// including whoever is hosting, connects as a client (even from the same
// machine, in another terminal). This works because Citadels is strictly
// turn-based: TurnManager only ever calls one IPlayerStrategy at a time, so the
// server needs no concurrency beyond accepting connections one at a time up
// front - see net/NetworkPlayerStrategy.hpp.
int runServer(int port, int playerCount) {
    core::GameData data;
    try {
        data = loadGameData();
    } catch (const std::exception& e) {
        std::cerr << "Failed to load game data from " << CITADELS_CONFIG_DIR << ": " << e.what() << "\n";
        return 1;
    }

    net::TcpListener listener;
    if (!listener.listenOn(port)) {
        std::cerr << "Could not listen on port " << port << ". Is something else already using it?\n";
        return 1;
    }
    std::cout << "Listening on port " << port << " for " << playerCount << " player(s).\n";
    std::cout << "Everyone, including you, should now run:\n";
    std::cout << "  ./citadels --join <this machine's LAN IP> " << port << "\n\n";

    std::vector<net::TcpConnection> connections;
    std::vector<std::string> names;
    while (static_cast<int>(connections.size()) < playerCount) {
        auto conn = listener.accept();
        if (!conn) continue;

        std::string name = "Player " + std::to_string(connections.size() + 1);
        auto line = conn->recvLine();
        if (line) {
            try {
                auto msg = nlohmann::json::parse(*line);
                if (msg.value("type", "") == "join") {
                    std::string requested = msg.value("name", "");
                    if (!requested.empty()) name = requested;
                }
            } catch (const std::exception&) {
                // Malformed join message: fall back to the default name above.
            }
        }

        nlohmann::json welcome;
        welcome["type"] = "welcome";
        welcome["playerId"] = static_cast<int>(connections.size());
        welcome["playerName"] = name;
        conn->sendLine(welcome.dump());

        std::cout << "  " << name << " connected (" << connections.size() + 1 << "/" << playerCount << ")\n";
        names.push_back(name);
        connections.push_back(std::move(*conn));
    }

    core::GameConfig config;
    config.characterCast = data.rules.defaultCharacterCast;
    config.uniqueDistrictCast = data.rules.defaultUniqueDistrictCast;
    for (const auto& name : names) {
        core::PlayerConfig pc;
        pc.name = name;
        pc.isHuman = true;
        config.players.push_back(pc);
    }

    // Built after every connection is collected: NetworkPlayerStrategy holds a
    // reference into `connections`, which must not reallocate afterward.
    std::vector<std::unique_ptr<net::NetworkPlayerStrategy>> strategies;
    strategies.reserve(connections.size());
    for (auto& conn : connections) strategies.push_back(std::make_unique<net::NetworkPlayerStrategy>(conn));
    std::vector<core::IPlayerStrategy*> strategyPtrs;
    for (auto& s : strategies) strategyPtrs.push_back(s.get());

    std::unique_ptr<core::Game> game;
    auto created = core::Game::create(config, data, strategyPtrs, game);
    if (!created) {
        std::cerr << "Could not start the game: the configuration was rejected.\n";
        return 1;
    }

    std::cout << "\nAll players connected. Starting the game...\n";
    try {
        while (!game->isGameOver()) {
            game->runRound();
            broadcastRoundComplete(connections, *game);
        }
    } catch (const std::exception& e) {
        std::cerr << "Game ended early: " << e.what() << "\n";
        return 1;
    }

    broadcastGameOver(connections, *game);
    std::cout << "Game complete.\n";
    return 0;
}

// The client is just a terminal for one remote player: it reuses the exact same
// ConsoleStrategy that drives a local hotseat turn, except the GameView and
// DecisionRequest it renders arrive over the network instead of straight from
// the engine, and its answers go back the same way.
int runClient(const std::string& host, int port) {
    core::GameData data;
    try {
        data = loadGameData();
    } catch (const std::exception& e) {
        std::cerr << "Failed to load game data from " << CITADELS_CONFIG_DIR << ": " << e.what() << "\n";
        return 1;
    }

    std::cout << "Connecting to " << host << ":" << port << "...\n";
    auto conn = net::TcpConnection::connectTo(host, port);
    if (!conn) {
        std::cerr << "Could not connect to " << host << ":" << port << ".\n";
        return 1;
    }

    std::string name = cli::readLine("Your name: ");
    if (name.empty()) name = "Player";

    nlohmann::json joinMsg;
    joinMsg["type"] = "join";
    joinMsg["name"] = name;
    if (!conn->sendLine(joinMsg.dump())) {
        std::cerr << "Lost connection before the game started.\n";
        return 1;
    }

    auto welcomeLine = conn->recvLine();
    if (!welcomeLine) {
        std::cerr << "Server closed the connection before the game started.\n";
        return 1;
    }
    nlohmann::json welcome = nlohmann::json::parse(*welcomeLine);
    int playerId = welcome.value("playerId", 0);
    std::string confirmedName = welcome.value("playerName", name);

    std::cout << "Connected as " << confirmedName << ". Waiting for the other players...\n";

    cli::HotseatSession session(/* solo = */ true);
    cli::ConsoleStrategy localUi(playerId, confirmedName, session, data.characters);

    while (true) {
        auto line = conn->recvLine();
        if (!line) {
            std::cout << "\nDisconnected from the server.\n";
            return 1;
        }

        nlohmann::json msg;
        try {
            msg = nlohmann::json::parse(*line);
        } catch (const std::exception&) {
            continue;
        }
        const std::string type = msg.value("type", "");

        if (type == "chooseCharacter") {
            auto view = net::gameViewFromJson(msg.at("view"));
            auto offered = msg.at("offered").get<std::vector<std::string>>();
            auto choice = localUi.chooseCharacter(view, offered);
            nlohmann::json reply{{"type", "chooseCharacterReply"}, {"characterId", choice}};
            conn->sendLine(reply.dump());
        } else if (type == "chooseAction") {
            auto view = net::gameViewFromJson(msg.at("view"));
            auto action = localUi.chooseAction(view);
            nlohmann::json reply{{"type", "chooseActionReply"},
                                  {"action", action == core::Action::CollectGold ? "gold" : "draw"}};
            conn->sendLine(reply.dump());
        } else if (type == "decide") {
            auto view = net::gameViewFromJson(msg.at("view"));
            auto request = net::decisionRequestFromJson(msg.at("request"));
            auto decision = localUi.decide(view, request);
            nlohmann::json reply{{"type", "decideReply"}, {"decision", net::toJson(decision)}};
            conn->sendLine(reply.dump());
        } else if (type == "roundComplete") {
            cli::clearScreen();
            std::cout << "========================================\n";
            std::cout << "  Round " << msg.value("roundNumber", 0) << " complete.\n";
            std::cout << "========================================\n\n";
            for (const auto& p : msg.value("players", nlohmann::json::array())) {
                std::cout << "  " << p.value("name", std::string()) << " | Gold: " << p.value("gold", 0)
                          << " | Districts: " << p.value("districts", 0) << "\n";
            }
            std::cout << "\nWaiting for the next round...\n";
        } else if (type == "gameOver") {
            cli::clearScreen();
            std::cout << "========================================\n";
            std::cout << "              FINAL SCORES\n";
            std::cout << "========================================\n\n";
            for (const auto& s : msg.value("scores", nlohmann::json::array())) {
                bool isWinner = s.value("isWinner", false);
                std::cout << (isWinner ? "* " : "  ") << s.value("name", std::string()) << "\n";
                std::cout << "    Base: " << s.value("base", 0) << "  Diversity: " << s.value("diversity", 0)
                          << "  Completion: " << s.value("completion", 0) << "  Unique: " << s.value("unique", 0)
                          << "  -> Total: " << s.value("total", 0) << "\n\n";
            }
            std::cout << "Thanks for playing!\n";
            return 0;
        }
    }
}

void printUsage() {
    std::cout << "Usage:\n";
    std::cout << "  ./citadels                           Local hotseat game (one keyboard)\n";
    std::cout << "  ./citadels --host <port> <players>    Start a LAN game and wait for players\n";
    std::cout << "  ./citadels --join <host> <port>       Join a LAN game as one player\n";
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);

    if (args.empty()) {
        return runHotseat();
    }
    if (args[0] == "--host" && args.size() == 3) {
        int port = std::atoi(args[1].c_str());
        int playerCount = std::atoi(args[2].c_str());
        if (port <= 0 || playerCount <= 0) {
            printUsage();
            return 1;
        }
        return runServer(port, playerCount);
    }
    if (args[0] == "--join" && args.size() == 3) {
        int port = std::atoi(args[2].c_str());
        if (port <= 0) {
            printUsage();
            return 1;
        }
        return runClient(args[1], port);
    }

    printUsage();
    return 1;
}
