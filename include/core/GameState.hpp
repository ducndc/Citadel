#pragma once

#include <optional>
#include <random>
#include <string>
#include <vector>

#include "core/Event.hpp"
#include "core/GamePhase.hpp"
#include "models/Deck.hpp"
#include "models/DistrictCard.hpp"
#include "models/Player.hpp"

namespace citadels::core {

// One slot in this round's turn order: which player, which of their character slots
// (0 or 1), and the character's rank (cached for sorting/calling).
struct TurnOrderEntry {
    int playerIndex;
    int slotIndex;
    int rank;
    std::string characterId;
};

enum class SelectionMode { Standard, TwoPlayer, ThreePlayer };

struct SelectionState {
    bool active = false;
    bool nineCharacters = false;
    SelectionMode mode = SelectionMode::Standard;

    std::vector<std::string> pool;  // remaining character ids available to be picked
    std::vector<std::string> faceUpDiscards;    // public
    std::vector<std::string> faceDownDiscards;  // hidden from all players

    std::vector<int> pickOrder;  // player index for each pick step, in order
    std::size_t pickCursor = 0;

    bool reinjectSavedFacedownBeforeLastPick = false;  // "7-player" style special rule
    std::optional<std::string> savedFacedownCard;
    std::vector<std::size_t> autoDiscardAfterPickIndex;  // 3-player mid-round discard

    bool awaitingAutoDiscardEveryPick = false;  // 2-player: discard 1 after every pick but the last

    // Deliberately independent of `active`: finalizeIfComplete() flips `active` to
    // false at the exact moment the last pick is recorded, so gating completion on
    // `active` made this flip false right when it needed to become true, leaving the
    // driving loop one iteration short of noticing completion (it would re-read
    // pickOrder[pickCursor] one past the end). `active` still separately tracks
    // "selection phase in progress" for GameView's hidden-information redaction.
    bool isComplete() const { return pickCursor >= pickOrder.size(); }
    int currentPickingPlayer() const { return pickOrder[pickCursor]; }
};

struct GameState {
    GamePhase phase = GamePhase::GameSetup;
    int roundNumber = 0;
    int crownHolderIndex = 0;

    std::vector<models::Player> players;
    models::Deck<models::DistrictCard> districtDeck;

    SelectionState selection;
    std::vector<TurnOrderEntry> turnOrder;
    std::size_t turnOrderCursor = 0;

    int taxCollectorPool = 0;

    // Round-scoped pending effects, reset at the start of each round.
    std::optional<std::string> killedCharacterId;
    struct PendingRobbery {
        int thiefPlayerIndex;
        std::string targetCharacterId;
    };
    std::optional<PendingRobbery> pendingRobbery;
    int rank8ProtectedPlayerIndex = -1;  // Bishop/Abbot/Cardinal: immune to Warlord-family this round

    bool gameEndTriggered = false;
    int gameEndTriggeredByPlayerIndex = -1;

    std::mt19937 rng;
    EventBus eventBus;

    models::Player& player(int index) { return players[static_cast<std::size_t>(index)]; }
    const models::Player& player(int index) const { return players[static_cast<std::size_t>(index)]; }
};

} // namespace citadels::core
