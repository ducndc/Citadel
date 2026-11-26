#include "cli/ConsoleUI.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>

#include "models/DistrictType.hpp"

namespace citadels::cli {

using core::Action;
using core::Decision;
using core::DecisionRequest;
using core::GameView;

ConsoleStrategy::ConsoleStrategy(int playerId, std::string playerName, HotseatSession& session,
                                  const core::CharacterCatalog& characters)
    : playerId_(playerId), playerName_(std::move(playerName)), session_(session), characters_(characters) {}

void ConsoleStrategy::printStatusHeader(const GameView& view) const {
    std::cout << "========================================\n";
    std::cout << "           CITADELS - REVISED\n";
    std::cout << "========================================\n\n";
    std::cout << "Round: " << view.roundNumber << "\n";
    if (view.crownHolderIndex >= 0 &&
        static_cast<std::size_t>(view.crownHolderIndex) < view.players.size()) {
        std::cout << "Crown Holder: " << view.players[static_cast<std::size_t>(view.crownHolderIndex)].name << "\n";
    }

    std::cout << "\n----------------------------------------\n";
    std::cout << "PLAYER STATUS\n";
    std::cout << "----------------------------------------\n";
    for (const auto& p : view.players) {
        std::cout << p.name << " | Gold: " << p.gold << " | Districts: " << p.city.size();
        if (p.id == view.viewerPlayerId) std::cout << "  (you)";
        std::cout << "\n";
    }

    const models::CharacterSlot* activeSlot = nullptr;
    for (const auto& slot : view.ownSlots) {
        if (slot.revealed && !slot.hasCompletedTurn) {
            activeSlot = &slot;
            break;
        }
    }

    std::cout << "\n----------------------------------------\n";
    std::cout << "YOUR TURN - " << playerName_ << "\n";
    std::cout << "----------------------------------------\n\n";
    if (activeSlot) {
        const auto* def = characters_.find(activeSlot->characterId);
        std::cout << "Character: " << (def ? def->name : activeSlot->characterId) << "\n";
    }
    std::cout << "Gold: " << view.ownGold << "\n\n";

    auto ownIt = std::find_if(view.players.begin(), view.players.end(),
                               [&](const core::PublicPlayerInfo& p) { return p.id == view.viewerPlayerId; });
    if (ownIt != view.players.end() && !ownIt->city.empty()) {
        std::cout << "Your City:\n";
        for (std::size_t i = 0; i < ownIt->city.size(); ++i) {
            const auto& d = ownIt->city[i];
            std::cout << "  " << (i + 1) << ". " << d.name << "  (" << models::toString(d.type)
                       << ", cost " << d.cost << ")\n";
        }
        std::cout << "\n";
    }

    if (!view.ownHand.empty()) {
        std::cout << "Your Hand:\n";
        for (std::size_t i = 0; i < view.ownHand.size(); ++i) {
            const auto& c = view.ownHand[i];
            std::cout << "  " << (i + 1) << ". " << c.name << "  (" << models::toString(c.type)
                       << ", cost " << c.buildCost << ")\n";
        }
        std::cout << "\n";
    }
}

std::string ConsoleStrategy::chooseCharacter(const GameView& view, const std::vector<std::string>& offered) {
    session_.ensureActive(playerId_, playerName_);
    std::cout << "========================================\n";
    std::cout << "   CITADELS - CHARACTER SELECTION\n";
    std::cout << "========================================\n\n";
    std::cout << "Round " << view.roundNumber << " - " << playerName_ << ", choose your secret character:\n\n";
    for (std::size_t i = 0; i < offered.size(); ++i) {
        const auto* def = characters_.find(offered[i]);
        std::cout << "  " << (i + 1) << ". " << (def ? def->name : offered[i]);
        if (def) std::cout << " (rank " << def->rank << ") - " << def->summary;
        std::cout << "\n";
    }
    int choice = readMenuChoice("\nChoose: ", 1, static_cast<int>(offered.size()));
    return offered[static_cast<std::size_t>(choice - 1)];
}

Action ConsoleStrategy::chooseAction(const GameView& view) {
    session_.ensureActive(playerId_, playerName_);
    printStatusHeader(view);
    std::cout << "Choose an action:\n\n";
    std::cout << "  1. Collect 2 Gold\n";
    std::cout << "  2. Draw 2 District Cards\n";
    int choice = readMenuChoice("\nChoose: ", 1, 2);
    return choice == 1 ? Action::CollectGold : Action::DrawCards;
}

Decision ConsoleStrategy::decide(const GameView& view, const DecisionRequest& request) {
    session_.ensureActive(playerId_, playerName_);
    printStatusHeader(view);
    std::cout << request.prompt << "\n\n";
    for (std::size_t i = 0; i < request.options.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << request.options[i].label << "\n";
    }
    if (request.options.empty()) {
        std::cout << "(nothing available)\n";
        return Decision::decline();
    }
    if (request.optional) {
        std::cout << "  0. " << (request.allowMultiple ? "None" : "Skip") << "\n";
    }

    if (request.allowMultiple) {
        std::string line = readLine("\nEnter numbers separated by spaces (0 for none): ");
        std::istringstream iss(line);
        std::vector<std::string> chosen;
        int n;
        while (iss >> n) {
            if (n == 0) continue;
            if (n >= 1 && static_cast<std::size_t>(n) <= request.options.size()) {
                chosen.push_back(request.options[static_cast<std::size_t>(n - 1)].id);
            }
        }
        if (chosen.empty()) return Decision::decline();
        return Decision::chooseMany(std::move(chosen));
    }

    int choice = readMenuChoice("\nChoose: ", request.optional ? 0 : 1, static_cast<int>(request.options.size()));
    if (choice == 0) return Decision::decline();
    return Decision::choose(request.options[static_cast<std::size_t>(choice - 1)].id);
}

} // namespace citadels::cli
