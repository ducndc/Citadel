#include "systems/CharacterSelectionSystem.hpp"

#include <algorithm>
#include <cassert>
#include <stdexcept>

namespace citadels::systems {

using core::GameState;
using core::SelectionMode;
using core::SelectionState;

namespace {

std::string takeRandom(std::vector<std::string>& pool, std::mt19937& rng) {
    std::uniform_int_distribution<std::size_t> dist(0, pool.size() - 1);
    std::size_t idx = dist(rng);
    std::string card = pool[idx];
    pool.erase(pool.begin() + static_cast<long>(idx));
    return card;
}

void removeFromPool(std::vector<std::string>& pool, const std::string& id) {
    auto it = std::find(pool.begin(), pool.end(), id);
    if (it == pool.end()) {
        throw std::logic_error("Attempted to pick a character not in the current offer: " + id);
    }
    pool.erase(it);
}

} // namespace

CharacterSelectionSystem::CharacterSelectionSystem(const core::RulesConfig& rules,
                                                     const core::CharacterCatalog& characters)
    : rules_(rules), characters_(characters) {}

void CharacterSelectionSystem::begin(GameState& state, const std::vector<std::string>& characterCast,
                                      int playerCount, int crownHolderIndex) const {
    state.selection = SelectionState{};
    state.selection.active = true;
    state.selection.nineCharacters = characterCast.size() == 9;

    if (playerCount == 2) {
        beginTwoPlayer(state, characterCast, crownHolderIndex);
    } else if (playerCount == 3) {
        beginThreePlayer(state, characterCast, crownHolderIndex);
    } else {
        beginStandard(state, characterCast, playerCount, crownHolderIndex);
    }
}

void CharacterSelectionSystem::beginStandard(GameState& state, const std::vector<std::string>& cast,
                                              int playerCount, int crownHolderIndex) const {
    auto& sel = state.selection;
    sel.mode = SelectionMode::Standard;
    sel.pool = cast;

    const auto& entry = rules_.selectionEntry(playerCount, sel.nineCharacters);

    for (int i = 0; i < entry.faceUp; ++i) {
        std::string card = takeRandom(sel.pool, state.rng);
        while (rules_.rank4NeverFaceUpDiscard && characters_.find(card)->rank == 4) {
            sel.pool.push_back(card);
            card = takeRandom(sel.pool, state.rng);
        }
        sel.faceUpDiscards.push_back(card);
    }

    sel.reinjectSavedFacedownBeforeLastPick = (entry.specialRule == "sevenPlayer");
    for (int i = 0; i < entry.faceDown; ++i) {
        std::string card = takeRandom(sel.pool, state.rng);
        if (sel.reinjectSavedFacedownBeforeLastPick && i == 0) {
            sel.savedFacedownCard = card;
        } else {
            sel.faceDownDiscards.push_back(card);
        }
    }

    sel.pickOrder.reserve(static_cast<std::size_t>(playerCount));
    for (int i = 0; i < playerCount; ++i) {
        sel.pickOrder.push_back((crownHolderIndex + i) % playerCount);
    }
}

void CharacterSelectionSystem::beginTwoPlayer(GameState& state, const std::vector<std::string>& cast,
                                               int crownHolderIndex) const {
    auto& sel = state.selection;
    sel.mode = SelectionMode::TwoPlayer;
    sel.pool = cast;

    sel.faceDownDiscards.push_back(takeRandom(sel.pool, state.rng));

    int opponent = 1 - crownHolderIndex;
    sel.pickOrder = {crownHolderIndex, opponent, crownHolderIndex, opponent};
    sel.awaitingAutoDiscardEveryPick = true;
}

void CharacterSelectionSystem::beginThreePlayer(GameState& state, const std::vector<std::string>& cast,
                                                 int crownHolderIndex) const {
    auto& sel = state.selection;
    sel.mode = SelectionMode::ThreePlayer;
    sel.pool = cast;

    sel.faceDownDiscards.push_back(takeRandom(sel.pool, state.rng));

    int p1 = crownHolderIndex;
    int p2 = (crownHolderIndex + 1) % 3;
    int p3 = (crownHolderIndex + 2) % 3;
    sel.pickOrder = {p1, p2, p3, p1, p2, p3};
    sel.autoDiscardAfterPickIndex = {2};  // after p3's first pick (index 2), random mid-discard
}

const std::vector<std::string>& CharacterSelectionSystem::currentOffer(const GameState& state) const {
    return state.selection.pool;
}

int CharacterSelectionSystem::currentPickingPlayerIndex(const GameState& state) const {
    return state.selection.currentPickingPlayer();
}

void CharacterSelectionSystem::pick(GameState& state, const std::string& chosenId) const {
    auto& sel = state.selection;
    if (sel.isComplete()) {
        throw std::logic_error("Character selection already complete");
    }

    removeFromPool(sel.pool, chosenId);
    int playerIndex = sel.currentPickingPlayer();
    models::CharacterSlot slot;
    slot.characterId = chosenId;
    state.player(playerIndex).slots.push_back(slot);

    std::size_t completedPickIndex = sel.pickCursor;
    sel.pickCursor += 1;

    if (sel.mode == SelectionMode::Standard) {
        if (sel.reinjectSavedFacedownBeforeLastPick &&
            sel.pickCursor == sel.pickOrder.size() - 1 && sel.savedFacedownCard) {
            sel.pool.push_back(*sel.savedFacedownCard);
            sel.savedFacedownCard.reset();
        }
    } else if (sel.mode == SelectionMode::TwoPlayer) {
        bool isLastPick = sel.pickCursor == sel.pickOrder.size();
        if (sel.awaitingAutoDiscardEveryPick && !isLastPick && !sel.pool.empty()) {
            sel.faceDownDiscards.push_back(takeRandom(sel.pool, state.rng));
        }
    } else if (sel.mode == SelectionMode::ThreePlayer) {
        bool shouldDiscard = std::find(sel.autoDiscardAfterPickIndex.begin(),
                                        sel.autoDiscardAfterPickIndex.end(),
                                        completedPickIndex) != sel.autoDiscardAfterPickIndex.end();
        if (shouldDiscard && !sel.pool.empty()) {
            sel.faceDownDiscards.push_back(takeRandom(sel.pool, state.rng));
        }
    }

    finalizeIfComplete(state);
}

void CharacterSelectionSystem::finalizeIfComplete(GameState& state) const {
    auto& sel = state.selection;
    if (!sel.isComplete()) return;
    while (!sel.pool.empty()) {
        sel.faceDownDiscards.push_back(takeRandom(sel.pool, state.rng));
    }
    sel.active = false;
}

} // namespace citadels::systems
