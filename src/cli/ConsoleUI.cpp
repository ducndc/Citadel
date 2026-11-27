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
                                  const core::CharacterCatalog& characters, const i18n::Translator& translator)
    : playerId_(playerId),
      playerName_(std::move(playerName)),
      session_(session),
      characters_(characters),
      translator_(translator) {}

void ConsoleStrategy::printPlayerStatusTable(const GameView& view) const {
    const auto& t = translator_;
    std::cout << t.tr("Round: ") << view.roundNumber << "\n";
    if (view.crownHolderIndex >= 0 &&
        static_cast<std::size_t>(view.crownHolderIndex) < view.players.size()) {
        std::cout << t.tr("Crown Holder: ") << view.players[static_cast<std::size_t>(view.crownHolderIndex)].name
                   << "\n";
    }

    std::cout << "\n----------------------------------------\n";
    std::cout << t.tr("PLAYER STATUS") << "\n";
    std::cout << "----------------------------------------\n";
    for (const auto& p : view.players) {
        std::cout << (p.id == view.crownHolderIndex ? "♚ " : "  ") << p.name << t.tr(" | Gold: ") << p.gold
                   << t.tr(" | Districts: ") << p.city.size() << t.tr(" | Hand: ") << p.handSize;
        if (!p.revealedCharacterIds.empty()) {
            std::cout << t.tr(" | Playing: ");
            for (std::size_t i = 0; i < p.revealedCharacterIds.size(); ++i) {
                if (i > 0) std::cout << ", ";
                const auto* def = characters_.find(p.revealedCharacterIds[i]);
                std::cout << (def ? def->name : p.revealedCharacterIds[i]);
            }
        }
        if (p.id == view.viewerPlayerId) std::cout << t.tr("  (you)");
        std::cout << "\n";
    }
}

void ConsoleStrategy::printStatusHeader(const GameView& view) const {
    const auto& t = translator_;
    std::cout << "========================================\n";
    std::cout << "           " << t.tr("CITADELS - REVISED") << "\n";
    std::cout << "========================================\n\n";
    printPlayerStatusTable(view);

    const models::CharacterSlot* activeSlot = nullptr;
    for (const auto& slot : view.ownSlots) {
        if (slot.revealed && !slot.hasCompletedTurn) {
            activeSlot = &slot;
            break;
        }
    }

    std::cout << "\n----------------------------------------\n";
    std::cout << t.tr("YOUR TURN - ") << playerName_ << "\n";
    std::cout << "----------------------------------------\n\n";
    if (activeSlot) {
        const auto* def = characters_.find(activeSlot->characterId);
        std::cout << t.tr("Character: ") << (def ? def->name : activeSlot->characterId) << "\n";
    }
    std::cout << t.tr("Gold: ") << view.ownGold << "\n\n";

    auto ownIt = std::find_if(view.players.begin(), view.players.end(),
                               [&](const core::PublicPlayerInfo& p) { return p.id == view.viewerPlayerId; });
    if (ownIt != view.players.end() && !ownIt->city.empty()) {
        std::cout << t.tr("Your City:") << "\n";
        for (std::size_t i = 0; i < ownIt->city.size(); ++i) {
            const auto& d = ownIt->city[i];
            std::cout << "  " << (i + 1) << ". " << d.name << "  (" << t.tr(models::toString(d.type))
                       << t.tr(", cost ") << d.cost << ")\n";
        }
        std::cout << "\n";
    }

    if (!view.ownHand.empty()) {
        std::cout << t.tr("Your Hand:") << "\n";
        for (std::size_t i = 0; i < view.ownHand.size(); ++i) {
            const auto& c = view.ownHand[i];
            std::cout << "  " << (i + 1) << ". " << c.name << "  (" << t.tr(models::toString(c.type))
                       << t.tr(", cost ") << c.buildCost << ")\n";
        }
        std::cout << "\n";
    }
}

std::string ConsoleStrategy::chooseCharacter(const GameView& view, const std::vector<std::string>& offered) {
    session_.ensureActive(playerId_, playerName_);
    const auto& t = translator_;
    std::cout << "========================================\n";
    std::cout << "   " << t.tr("CITADELS - CHARACTER SELECTION") << "\n";
    std::cout << "========================================\n\n";
    printPlayerStatusTable(view);
    std::cout << "\n" << playerName_ << t.tr(", choose your secret character:") << "\n\n";
    for (std::size_t i = 0; i < offered.size(); ++i) {
        const auto* def = characters_.find(offered[i]);
        std::cout << "  " << (i + 1) << ". " << (def ? def->name : offered[i]);
        if (def) std::cout << t.tr(" (rank ") << def->rank << t.tr(") - ") << def->summary;
        std::cout << "\n";
    }
    int choice = readMenuChoice(t.tr("\nChoose: "), 1, static_cast<int>(offered.size()), t);
    return offered[static_cast<std::size_t>(choice - 1)];
}

Action ConsoleStrategy::chooseAction(const GameView& view) {
    session_.ensureActive(playerId_, playerName_);
    const auto& t = translator_;
    printStatusHeader(view);
    std::cout << t.tr("Choose an action:") << "\n\n";
    std::cout << "  1. " << t.tr("Collect 2 Gold") << "\n";
    std::cout << "  2. " << t.tr("Draw 2 District Cards") << "\n";
    int choice = readMenuChoice(t.tr("\nChoose: "), 1, 2, t);
    return choice == 1 ? Action::CollectGold : Action::DrawCards;
}

Decision ConsoleStrategy::decide(const GameView& view, const DecisionRequest& request) {
    session_.ensureActive(playerId_, playerName_);
    const auto& t = translator_;
    printStatusHeader(view);
    std::cout << t.tr(request.prompt) << "\n\n";
    for (std::size_t i = 0; i < request.options.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << t.tr(request.options[i].label) << "\n";
    }
    if (request.options.empty()) {
        std::cout << t.tr("(nothing available)") << "\n";
        return Decision::decline();
    }
    if (request.optional) {
        std::cout << "  0. " << (request.allowMultiple ? t.tr("None") : t.tr("Skip")) << "\n";
    }

    if (request.allowMultiple) {
        std::string line = readLine(t.tr("\nEnter numbers separated by spaces (0 for none): "));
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

    int choice = readMenuChoice(t.tr("\nChoose: "), request.optional ? 0 : 1,
                                  static_cast<int>(request.options.size()), t);
    if (choice == 0) return Decision::decline();
    return Decision::choose(request.options[static_cast<std::size_t>(choice - 1)].id);
}

void ConsoleStrategy::notify(const GameView& view, core::NoticeKind kind, int amount) {
    session_.ensureActive(playerId_, playerName_);
    const auto& t = translator_;
    printPlayerStatusTable(view);
    std::cout << "\n";
    if (kind == core::NoticeKind::Killed) {
        std::cout << t.tr("You were assassinated this round. Your turn is skipped entirely.") << "\n";
    } else {
        std::cout << t.tr("The Thief struck! They took all ") << amount << t.tr(" of your gold the moment you were revealed.")
                   << "\n";
    }
    std::cout << "\n" << t.tr("Press Enter to continue...");
    std::cin.get();
}

} // namespace citadels::cli
