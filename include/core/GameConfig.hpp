#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "models/Player.hpp"

namespace citadels::core {

struct PlayerConfig {
    std::string name;
    bool isHuman = true;
    models::AIDifficulty aiDifficulty = models::AIDifficulty::Normal;
};

struct GameConfig {
    std::vector<PlayerConfig> players;  // size = player count (2-8)
    std::vector<std::string> characterCast;        // 8 or 9 character ids, one per rank
    std::vector<std::string> uniqueDistrictCast;    // exactly 14 unique district ids
    std::uint32_t rngSeed = std::random_device{}();

    int playerCount() const { return static_cast<int>(players.size()); }
    bool usesNineCharacters() const { return characterCast.size() == 9; }
};

enum class ConfigError {
    InvalidPlayerCount,
    InvalidCharacterCastSize,
    DuplicateCharacterRank,
    UnknownCharacterId,
    InvalidUniqueDistrictCastSize,
    UnknownUniqueDistrictId,
    CharacterNotAllowedForPlayerCount,
};

} // namespace citadels::core
