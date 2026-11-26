#include "core/GamePhase.hpp"

namespace citadels::core {

const char* toString(GamePhase phase) {
    switch (phase) {
        case GamePhase::GameSetup: return "GAME_SETUP";
        case GamePhase::RoundStart: return "ROUND_START";
        case GamePhase::CharacterSelection: return "CHARACTER_SELECTION";
        case GamePhase::CharacterReveal: return "CHARACTER_REVEAL";
        case GamePhase::PlayerTurn: return "PLAYER_TURN";
        case GamePhase::AbilityResolution: return "ABILITY_RESOLUTION";
        case GamePhase::ResourceCollection: return "RESOURCE_COLLECTION";
        case GamePhase::DistrictConstruction: return "DISTRICT_CONSTRUCTION";
        case GamePhase::TurnCompletion: return "TURN_COMPLETION";
        case GamePhase::RoundCompletion: return "ROUND_COMPLETION";
        case GamePhase::GameEndCheck: return "GAME_END_CHECK";
        case GamePhase::GameEnd: return "GAME_END";
    }
    return "UNKNOWN";
}

} // namespace citadels::core
