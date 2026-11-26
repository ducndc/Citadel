#pragma once

namespace citadels::core {

enum class GamePhase {
    GameSetup,
    RoundStart,
    CharacterSelection,
    CharacterReveal,
    PlayerTurn,
    AbilityResolution,
    ResourceCollection,
    DistrictConstruction,
    TurnCompletion,
    RoundCompletion,
    GameEndCheck,
    GameEnd
};

const char* toString(GamePhase phase);

} // namespace citadels::core
