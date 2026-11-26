#pragma once

#include <string>
#include <vector>

#include "models/City.hpp"
#include "models/DistrictCard.hpp"

namespace citadels::models {

enum class AIDifficulty { None, Easy, Normal, Hard };

// One character a player is controlling this round. Players hold 2 of these in
// 2-3 player games and 1 otherwise; modeling the slot (not the player) as the unit of
// "a turn" is what lets the same TurnManager loop handle both player counts.
struct CharacterSlot {
    std::string characterId;
    bool revealed = false;
    bool killed = false;
    bool bewitched = false;
    bool resourceActionTaken = false;
    bool abilityUsed = false;
    int buildsThisTurn = 0;
    int buildLimitOverride = -1;   // -1 = use the game's default build limit
    bool unlimitedTradeDistricts = false;  // Trader: Trade builds don't count toward limit
    bool hasCompletedTurn = false;
};

struct Player {
    int id = 0;
    std::string name;
    int gold = 0;
    std::vector<DistrictCard> hand;
    City city;

    bool isHuman = true;
    AIDifficulty aiDifficulty = AIDifficulty::None;
    bool isAlive = true;  // reserved for forward-compat; Citadels has no elimination

    std::vector<CharacterSlot> slots;  // size 1 (4-8p) or 2 (2-3p)

    bool allSlotsCompleted() const {
        for (const auto& s : slots) {
            if (!s.hasCompletedTurn) return false;
        }
        return !slots.empty();
    }
};

} // namespace citadels::models
