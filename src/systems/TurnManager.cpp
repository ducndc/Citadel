#include "systems/TurnManager.hpp"

#include <algorithm>
#include <stdexcept>

#include "abilities/ICharacterAbility.hpp"
#include "core/Decision.hpp"
#include "core/GameView.hpp"
#include "systems/ConstructionManager.hpp"
#include "systems/ResourceManager.hpp"

namespace citadels::systems {

using core::Decision;
using core::DecisionKind;
using core::DecisionOption;
using core::DecisionRequest;
using core::GamePhase;
using core::GameState;
using core::IDecisionProvider;
using core::IPlayerStrategy;
using core::TurnOrderEntry;

TurnManager::TurnManager(const core::RulesConfig& rules, const core::CharacterCatalog& characters,
                          const core::DistrictCatalog& districts,
                          const std::vector<std::string>& characterCast,
                          const abilities::AbilityRegistry& abilities, CharacterSelectionSystem& selection)
    : rules_(rules),
      characters_(characters),
      districts_(districts),
      characterCast_(characterCast),
      abilities_(abilities),
      selection_(selection) {}

void TurnManager::resetRoundScopedState(GameState& state) {
    state.phase = GamePhase::RoundStart;
    for (auto& player : state.players) {
        player.slots.clear();
    }
    state.killedCharacterId.reset();
    state.pendingRobbery.reset();
    state.rank8ProtectedPlayerIndex = -1;
    state.turnOrder.clear();
    state.turnOrderCursor = 0;
}

void TurnManager::runRound(GameState& state, std::vector<IPlayerStrategy*>& providers) {
    resetRoundScopedState(state);
    runCharacterSelection(state, providers);
    runTurnLoop(state, providers);
}

void TurnManager::runCharacterSelection(GameState& state, std::vector<IPlayerStrategy*>& providers) {
    state.phase = GamePhase::CharacterSelection;
    const int playerCount = static_cast<int>(state.players.size());
    selection_.begin(state, characterCast_, playerCount, state.crownHolderIndex);

    while (!selection_.isComplete(state)) {
        const int picker = selection_.currentPickingPlayerIndex(state);
        const auto& offer = selection_.currentOffer(state);
        const core::GameView view = core::GameView::build(state, picker);
        std::string chosen = providers[static_cast<std::size_t>(picker)]->chooseCharacter(view, offer);
        if (std::find(offer.begin(), offer.end(), chosen) == offer.end()) {
            throw std::logic_error(
                "IPlayerStrategy::chooseCharacter returned an id not present in the offered set: " +
                chosen);
        }
        selection_.pick(state, chosen);
    }
}

void TurnManager::runTurnLoop(GameState& state, std::vector<IPlayerStrategy*>& providers) {
    buildTurnOrder(state);

    std::vector<IDecisionProvider*> decisionProviders(providers.begin(), providers.end());

    state.phase = GamePhase::PlayerTurn;
    for (state.turnOrderCursor = 0; state.turnOrderCursor < state.turnOrder.size();
         ++state.turnOrderCursor) {
        runSlot(state, providers, decisionProviders, state.turnOrder[state.turnOrderCursor]);
    }

    state.phase = GamePhase::RoundCompletion;
    state.phase = GamePhase::GameEndCheck;
    state.phase = state.gameEndTriggered ? GamePhase::GameEnd : GamePhase::RoundStart;
}

void TurnManager::buildTurnOrder(GameState& state) const {
    state.turnOrder.clear();
    for (std::size_t p = 0; p < state.players.size(); ++p) {
        const auto& slots = state.players[p].slots;
        for (std::size_t s = 0; s < slots.size(); ++s) {
            const auto* def = characters_.find(slots[s].characterId);
            const int rank = def ? def->rank : 0;
            state.turnOrder.push_back(TurnOrderEntry{static_cast<int>(p), static_cast<int>(s), rank,
                                                       slots[s].characterId});
        }
    }
    std::stable_sort(state.turnOrder.begin(), state.turnOrder.end(),
                      [](const TurnOrderEntry& a, const TurnOrderEntry& b) { return a.rank < b.rank; });
    state.turnOrderCursor = 0;
}

void TurnManager::runSlot(GameState& state, std::vector<IPlayerStrategy*>& providers,
                           std::vector<IDecisionProvider*>& decisionProviders,
                           const TurnOrderEntry& entry) const {
    const int playerIndex = entry.playerIndex;
    const int slotIndex = entry.slotIndex;
    auto& slot = state.player(playerIndex).slots[static_cast<std::size_t>(slotIndex)];

    state.phase = GamePhase::CharacterReveal;
    slot.revealed = true;
    state.eventBus.publish(core::CharacterRevealedEvent{playerIndex, slot.characterId, entry.rank});

    // Assassin: the named character's entire turn is skipped - no ability, no resource
    // action, no construction. Checked here (at reveal) rather than at pick time
    // because the kill is named by the Assassin during *their* turn but only takes
    // effect once the victim's rank is actually called.
    if (state.killedCharacterId && *state.killedCharacterId == slot.characterId) {
        slot.killed = true;
        state.eventBus.publish(core::PlayerKilledEvent{playerIndex, slot.characterId});
        slot.hasCompletedTurn = true;
        state.eventBus.publish(core::TurnEndedEvent{playerIndex, slot.characterId});
        providers[static_cast<std::size_t>(playerIndex)]->notify(core::GameView::build(state, playerIndex),
                                                                    core::NoticeKind::Killed);
        return;
    }

    // Thief: gold is stolen the instant the named character is revealed, before that
    // player can spend or protect it.
    if (state.pendingRobbery && state.pendingRobbery->targetCharacterId == slot.characterId) {
        auto& thief = state.player(state.pendingRobbery->thiefPlayerIndex);
        auto& victim = state.player(playerIndex);
        const int stolen = victim.gold;
        thief.gold += stolen;
        victim.gold = 0;
        state.pendingRobbery.reset();
        providers[static_cast<std::size_t>(playerIndex)]->notify(core::GameView::build(state, playerIndex),
                                                                    core::NoticeKind::Robbed, stolen);
    }

    state.eventBus.publish(core::TurnStartedEvent{playerIndex, slot.characterId});

    state.phase = GamePhase::AbilityResolution;
    if (auto* ability = abilities_.find(slot.characterId)) {
        abilities::AbilityContext ctx{state,      playerIndex, slotIndex,       rules_,
                                       characters_, districts_, characterCast_, decisionProviders};
        ability->resolve(ctx);
        slot.abilityUsed = true;
    }

    state.phase = GamePhase::ResourceCollection;
    runResourceCollection(state, providers, playerIndex, slotIndex);

    state.phase = GamePhase::DistrictConstruction;
    runConstruction(state, providers, playerIndex, slotIndex);

    state.phase = GamePhase::TurnCompletion;
    slot.hasCompletedTurn = true;
    state.eventBus.publish(core::TurnEndedEvent{playerIndex, slot.characterId});
}

void TurnManager::runResourceCollection(GameState& state, std::vector<IPlayerStrategy*>& providers,
                                         int playerIndex, int slotIndex) const {
    auto& slot = state.player(playerIndex).slots[static_cast<std::size_t>(slotIndex)];
    if (slot.resourceActionTaken) {
        return;  // an ability (e.g. a future Witch-style effect) already resolved this.
    }

    const core::GameView view = core::GameView::build(state, playerIndex);
    const core::Action action = providers[static_cast<std::size_t>(playerIndex)]->chooseAction(view);

    if (action == core::Action::CollectGold) {
        ResourceManager::collectGold(state, playerIndex, slotIndex, rules_);
        return;
    }

    auto drawn = ResourceManager::drawOptions(state, rules_);
    if (drawn.empty()) {
        ResourceManager::keepCards(state, playerIndex, slotIndex, rules_, std::move(drawn), {});
        return;
    }
    if (drawn.size() == 1) {
        ResourceManager::keepCards(state, playerIndex, slotIndex, rules_, std::move(drawn), {0});
        return;
    }

    std::vector<DecisionOption> options;
    options.reserve(drawn.size());
    for (std::size_t i = 0; i < drawn.size(); ++i) {
        options.push_back(DecisionOption{std::to_string(i), drawn[i].name});
    }
    const bool allowMultiple = rules_.drawKeepCount > 1;
    DecisionRequest request{DecisionKind::ChooseOwnHandCard, "Keep which card(s)?", options, false,
                             allowMultiple};
    Decision decision =
        providers[static_cast<std::size_t>(playerIndex)]->decide(core::GameView::build(state, playerIndex),
                                                                   request);

    std::vector<std::size_t> chosenIndices;
    if (!decision.declined) {
        for (const auto& id : decision.chosenOptionIds) {
            chosenIndices.push_back(std::stoul(id));
        }
    }
    if (chosenIndices.empty()) {
        chosenIndices.push_back(0);  // a conforming strategy must choose; fall back rather than lose cards.
    }
    ResourceManager::keepCards(state, playerIndex, slotIndex, rules_, std::move(drawn), chosenIndices);
}

void TurnManager::runConstruction(GameState& state, std::vector<IPlayerStrategy*>& providers,
                                   int playerIndex, int slotIndex) const {
    while (true) {
        auto& slot = state.player(playerIndex).slots[static_cast<std::size_t>(slotIndex)];
        const int limit = ConstructionManager::effectiveBuildLimit(slot, rules_);
        if (slot.buildsThisTurn >= limit) {
            return;
        }

        auto& player = state.player(playerIndex);
        if (player.hand.empty()) {
            return;
        }

        std::vector<DecisionOption> options;
        for (std::size_t i = 0; i < player.hand.size(); ++i) {
            const auto& card = player.hand[i];
            if (player.gold < card.buildCost) continue;
            if (player.city.hasDistrictNamed(card.name)) continue;
            options.push_back(DecisionOption{std::to_string(i), card.name});
        }
        if (options.empty()) {
            return;
        }

        DecisionRequest request{DecisionKind::ChooseOwnHandCard, "Build a district?", options, true,
                                 false};
        Decision decision = providers[static_cast<std::size_t>(playerIndex)]->decide(
            core::GameView::build(state, playerIndex), request);
        if (decision.declined) {
            return;
        }

        const std::size_t handIndex = std::stoul(decision.single());
        auto result = ConstructionManager::buildFromHand(state, playerIndex, slotIndex, handIndex, rules_);
        if (!result) {
            return;  // stale/invalid index from a non-conforming strategy; stop rather than loop forever.
        }
        checkGameEndTrigger(state, playerIndex);
    }
}

void TurnManager::checkGameEndTrigger(GameState& state, int playerIndex) const {
    if (state.gameEndTriggered) {
        return;
    }
    const int completionSize = rules_.cityCompletionSize(static_cast<int>(state.players.size()));
    if (state.player(playerIndex).city.effectiveSizeForCompletion() >= completionSize) {
        state.gameEndTriggered = true;
        state.gameEndTriggeredByPlayerIndex = playerIndex;
    }
}

} // namespace citadels::systems
