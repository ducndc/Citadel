#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/GameState.hpp"
#include "models/DistrictCard.hpp"

namespace citadels::core {

struct PublicDistrictInfo {
    std::string name;
    models::DistrictType type;
    int cost;
    bool isUnique;
    std::string uniqueId;
};

struct PublicPlayerInfo {
    int id;
    std::string name;
    int gold;
    std::vector<PublicDistrictInfo> city;
    std::size_t handSize;
    // Only set for slots already revealed this round; hidden otherwise.
    std::vector<std::string> revealedCharacterIds;
};

// A redacted, read-only snapshot of GameState for one specific viewer. This is the
// *only* channel IPlayerStrategy implementations (human or AI) may read from - engine
// code never hands a raw GameState& to the ai/cli layers. See docs/ARCHITECTURE.md §2.
struct GameView {
    int viewerPlayerId = -1;
    int roundNumber = 0;
    int crownHolderIndex = 0;
    std::size_t districtDeckSize = 0;

    std::vector<models::DistrictCard> ownHand;
    int ownGold = 0;
    std::vector<models::CharacterSlot> ownSlots;

    std::vector<PublicPlayerInfo> players;  // all players, including viewer (redacted for others)

    std::vector<std::string> faceUpDiscardedCharacters;  // public info from selection phase
    std::vector<std::string> currentSelectionOffer;      // only populated if it's the viewer's pick

    static GameView build(const GameState& state, int viewerPlayerId);
};

} // namespace citadels::core
