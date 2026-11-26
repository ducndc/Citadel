#include "core/GameView.hpp"

namespace citadels::core {

GameView GameView::build(const GameState& state, int viewerPlayerId) {
    GameView view;
    view.viewerPlayerId = viewerPlayerId;
    view.roundNumber = state.roundNumber;
    view.crownHolderIndex = state.crownHolderIndex;
    view.districtDeckSize = state.districtDeck.size();
    view.faceUpDiscardedCharacters = state.selection.faceUpDiscards;

    if (state.selection.active && !state.selection.pickOrder.empty() &&
        state.selection.pickCursor < state.selection.pickOrder.size() &&
        state.selection.currentPickingPlayer() == viewerPlayerId) {
        view.currentSelectionOffer = state.selection.pool;
    }

    const auto& viewer = state.player(viewerPlayerId);
    view.ownHand = viewer.hand;
    view.ownGold = viewer.gold;
    view.ownSlots = viewer.slots;

    for (const auto& player : state.players) {
        PublicPlayerInfo info;
        info.id = player.id;
        info.name = player.name;
        info.gold = player.gold;
        info.handSize = player.hand.size();
        for (const auto& d : player.city.districts()) {
            info.city.push_back(PublicDistrictInfo{d.name, d.type, d.buildCost, d.isUnique, d.uniqueId});
        }
        for (const auto& slot : player.slots) {
            if (slot.revealed) info.revealedCharacterIds.push_back(slot.characterId);
        }
        view.players.push_back(std::move(info));
    }

    return view;
}

} // namespace citadels::core
