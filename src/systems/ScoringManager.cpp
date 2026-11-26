#include "systems/ScoringManager.hpp"

#include <algorithm>

namespace citadels::systems {

using core::GameState;
using models::DistrictCard;
using models::DistrictType;

namespace {

DistrictType resolveType(const DistrictCard& card) {
    return card.chosenTypeOverride.value_or(card.type);
}

int uniqueDistrictBonusFor(const DistrictCard& card, const models::Player& player, int crownHolderIndex) {
    const auto& key = card.effectKey;
    if (key == "endGameFlatBonus") {
        return 2;  // Dragon Gate
    }
    if (key == "endGameBonusPerOddCostDistrict") {
        int count = 0;
        for (const auto& d : player.city.districts()) {
            if (d.buildCost % 2 != 0) ++count;
        }
        return count;
    }
    if (key == "endGameBonusIfThreeSameType") {
        for (int t = 0; t < 5; ++t) {
            if (player.city.countByType(static_cast<DistrictType>(t), resolveType) >= 3) return 3;
        }
        return 0;
    }
    if (key == "endGameBonusPerGoldInStash") {
        return player.gold;
    }
    if (key == "endGameBonusIfOnlyUnique") {
        return player.city.countUniqueDistricts(resolveType) == 1 ? 5 : 0;
    }
    if (key == "endGameBonusPerCardInHand") {
        return static_cast<int>(player.hand.size());
    }
    if (key == "endGameBonusIfHoldingCrown") {
        return player.id == crownHolderIndex ? 5 : 0;
    }
    if (key == "endGameBonusPerUniqueDistrict") {
        return player.city.countUniqueDistricts(resolveType);
    }
    return 0;
}

int secretVaultHandBonus(const models::Player& player) {
    for (const auto& card : player.hand) {
        if (card.uniqueId == "secret_vault") return 3;
    }
    return 0;
}

} // namespace

std::vector<PlayerScoreBreakdown> ScoringManager::score(const GameState& state) const {
    std::vector<PlayerScoreBreakdown> results;
    int playerCount = static_cast<int>(state.players.size());
    int completionSize = rules_.cityCompletionSize(playerCount);

    for (const auto& player : state.players) {
        PlayerScoreBreakdown breakdown;
        breakdown.playerId = player.id;
        breakdown.playerName = player.name;
        breakdown.baseScore = player.city.totalBuildCost();

        bool hasAll = true;
        for (auto requiredType : rules_.diversityTypes) {
            if (player.city.countByType(requiredType, resolveType) == 0) {
                hasAll = false;
                break;
            }
        }
        breakdown.diversityBonus = hasAll ? rules_.diversityBonus : 0;

        if (player.city.effectiveSizeForCompletion() >= completionSize) {
            breakdown.completionBonus = (player.id == state.gameEndTriggeredByPlayerIndex)
                                             ? rules_.completionBonusFirst
                                             : rules_.completionBonusOther;
        }

        int uniqueBonus = 0;
        for (const auto& d : player.city.districts()) {
            if (d.isUnique) {
                uniqueBonus += uniqueDistrictBonusFor(d, player, state.crownHolderIndex);
            }
        }
        uniqueBonus += secretVaultHandBonus(player);
        breakdown.uniqueDistrictBonus = uniqueBonus;

        breakdown.total =
            breakdown.baseScore + breakdown.diversityBonus + breakdown.completionBonus + breakdown.uniqueDistrictBonus;

        int highestRank = 0;
        for (const auto& slot : player.slots) {
            if (const auto* def = characters_.find(slot.characterId)) {
                highestRank = std::max(highestRank, def->rank);
            }
        }
        breakdown.highestRevealedRank = highestRank;

        results.push_back(breakdown);
    }

    return results;
}

std::size_t ScoringManager::determineWinner(const std::vector<PlayerScoreBreakdown>& scores) {
    std::size_t winner = 0;
    for (std::size_t i = 1; i < scores.size(); ++i) {
        const auto& candidate = scores[i];
        const auto& best = scores[winner];
        if (candidate.total > best.total ||
            (candidate.total == best.total && candidate.highestRevealedRank > best.highestRevealedRank)) {
            winner = i;
        }
    }
    return winner;
}

} // namespace citadels::systems
