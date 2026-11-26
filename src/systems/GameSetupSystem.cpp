#include "systems/GameSetupSystem.hpp"

#include <algorithm>
#include <set>

namespace citadels::systems {

using core::ConfigError;
using core::GameConfig;
using core::GameData;
using core::GameState;
using core::VoidResult;

VoidResult<ConfigError> validateConfig(const GameConfig& config, const GameData& data) {
    const int playerCount = config.playerCount();
    if (playerCount < data.rules.minPlayers || playerCount > data.rules.maxPlayers) {
        return VoidResult<ConfigError>::fail(ConfigError::InvalidPlayerCount);
    }

    const auto& cast = config.characterCast;
    if (cast.size() != 8 && cast.size() != 9) {
        return VoidResult<ConfigError>::fail(ConfigError::InvalidCharacterCastSize);
    }

    bool mandatesNine = std::find(data.rules.rank9MandatoryPlayerCounts.begin(),
                                   data.rules.rank9MandatoryPlayerCounts.end(),
                                   playerCount) != data.rules.rank9MandatoryPlayerCounts.end();
    if (mandatesNine && cast.size() != 9) {
        return VoidResult<ConfigError>::fail(ConfigError::InvalidCharacterCastSize);
    }

    std::set<int> ranksSeen;
    for (const auto& id : cast) {
        const auto* def = data.characters.find(id);
        if (!def) return VoidResult<ConfigError>::fail(ConfigError::UnknownCharacterId);
        if (!ranksSeen.insert(def->rank).second) {
            return VoidResult<ConfigError>::fail(ConfigError::DuplicateCharacterRank);
        }
    }

    bool hasQueen = std::find(cast.begin(), cast.end(), "queen") != cast.end();
    if (hasQueen && playerCount < data.rules.queenMinPlayers) {
        return VoidResult<ConfigError>::fail(ConfigError::CharacterNotAllowedForPlayerCount);
    }
    bool hasEmperor = std::find(cast.begin(), cast.end(), "emperor") != cast.end();
    const auto& disallowed = data.rules.emperorNotUsableWithPlayerCounts;
    if (hasEmperor && std::find(disallowed.begin(), disallowed.end(), playerCount) != disallowed.end()) {
        return VoidResult<ConfigError>::fail(ConfigError::CharacterNotAllowedForPlayerCount);
    }

    if (config.uniqueDistrictCast.size() != 14) {
        return VoidResult<ConfigError>::fail(ConfigError::InvalidUniqueDistrictCastSize);
    }
    std::set<std::string> uniqueSeen;
    for (const auto& id : config.uniqueDistrictCast) {
        if (!data.districts.findUnique(id)) {
            return VoidResult<ConfigError>::fail(ConfigError::UnknownUniqueDistrictId);
        }
        uniqueSeen.insert(id);
    }
    if (uniqueSeen.size() != config.uniqueDistrictCast.size()) {
        return VoidResult<ConfigError>::fail(ConfigError::UnknownUniqueDistrictId);
    }

    return VoidResult<ConfigError>::ok();
}

GameState initializeGame(const GameConfig& config, const GameData& data) {
    GameState state;
    state.rng.seed(config.rngSeed);
    state.phase = core::GamePhase::GameSetup;
    state.roundNumber = 0;
    state.crownHolderIndex = 0;

    // Build the physical district deck: all basic copies + the chosen 14 uniques.
    std::vector<models::DistrictCard> cards;
    int nextInstanceId = 1;
    for (const auto& def : data.districts.basic) {
        for (int i = 0; i < def.count; ++i) {
            models::DistrictCard card;
            card.instanceId = nextInstanceId++;
            card.name = def.name;
            card.type = def.type;
            card.buildCost = def.cost;
            card.isUnique = false;
            cards.push_back(card);
        }
    }
    for (const auto& id : config.uniqueDistrictCast) {
        const auto* def = data.districts.findUnique(id);
        models::DistrictCard card;
        card.instanceId = nextInstanceId++;
        card.name = def->name;
        card.type = models::DistrictType::Unique;
        card.buildCost = def->cost;
        card.isUnique = true;
        card.uniqueId = def->id;
        card.effectKey = def->effectKey;
        cards.push_back(card);
    }

    state.districtDeck = models::Deck<models::DistrictCard>(std::move(cards));
    state.districtDeck.shuffle(state.rng);

    int playerId = 0;
    for (const auto& pc : config.players) {
        models::Player player;
        player.id = playerId++;
        player.name = pc.name;
        player.isHuman = pc.isHuman;
        player.aiDifficulty = pc.aiDifficulty;
        player.gold = data.rules.startingGold;
        for (int i = 0; i < data.rules.startingHandSize; ++i) {
            auto card = state.districtDeck.draw();
            if (card) player.hand.push_back(*card);
        }
        state.players.push_back(std::move(player));
    }

    return state;
}

} // namespace citadels::systems
