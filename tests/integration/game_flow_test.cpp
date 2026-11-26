#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/Game.hpp"
#include "core/GameData.hpp"
#include "models/DistrictCard.hpp"
#include "models/DistrictType.hpp"
#include "systems/CharacterSelectionSystem.hpp"
#include "systems/TurnManager.hpp"

using namespace citadels;

namespace {

// Minimal, fully scripted IPlayerStrategy used to exercise TurnManager/Game
// deterministically. `namedTarget`, when set, is returned for any
// ChooseCharacterTarget decision (Assassin's kill / Thief's robbery); every other
// optional decision declines, and construction is either always refused
// (`neverBuild == true`, the default) or always takes the first legal option.
class ScriptedStrategy : public core::IPlayerStrategy {
public:
    std::vector<std::string> pickPreference;
    std::optional<std::string> namedTarget;
    bool neverBuild = true;

    std::string chooseCharacter(const core::GameView&, const std::vector<std::string>& offered) override {
        for (const auto& pref : pickPreference) {
            if (std::find(offered.begin(), offered.end(), pref) != offered.end()) return pref;
        }
        return offered.front();
    }

    core::Action chooseAction(const core::GameView&) override { return core::Action::CollectGold; }

    core::Decision decide(const core::GameView&, const core::DecisionRequest& request) override {
        if (request.kind == core::DecisionKind::ChooseCharacterTarget) {
            if (namedTarget) {
                for (const auto& opt : request.options) {
                    if (opt.id == *namedTarget) return core::Decision::choose(opt.id);
                }
            }
            return core::Decision::decline();
        }
        if (request.kind == core::DecisionKind::ChooseOwnHandCard) {
            if (neverBuild || request.options.empty()) return core::Decision::decline();
            return core::Decision::choose(request.options.front().id);
        }
        if (request.optional || request.options.empty()) return core::Decision::decline();
        return core::Decision::choose(request.options.front().id);
    }
};

core::GameData loadRealData() { return core::GameData::loadFromDirectory(CITADELS_CONFIG_DIR); }

std::vector<core::IPlayerStrategy*> asStrategyPointers(std::vector<ScriptedStrategy>& bots) {
    std::vector<core::IPlayerStrategy*> result;
    result.reserve(bots.size());
    for (auto& bot : bots) result.push_back(&bot);
    return result;
}

} // namespace

TEST(TurnManagerTest, AscendingRankOrderAndCrownTransferOnKing) {
    core::GameData data = loadRealData();
    abilities::AbilityRegistry abilities;
    systems::CharacterSelectionSystem selection(data.rules, data.characters);
    systems::TurnManager turnManager(data.rules, data.characters, data.districts,
                                      data.rules.defaultCharacterCast, abilities, selection);

    core::GameState state;
    state.players.resize(4);
    for (int i = 0; i < 4; ++i) {
        state.players[static_cast<std::size_t>(i)].id = i;
        state.players[static_cast<std::size_t>(i)].name = "P" + std::to_string(i);
        state.players[static_cast<std::size_t>(i)].gold = 2;
    }
    // Assigned deliberately out of rank order to prove TurnManager sorts by rank, not
    // by player index or assignment order.
    state.players[0].slots.push_back(models::CharacterSlot{"warlord"});
    state.players[1].slots.push_back(models::CharacterSlot{"assassin"});
    state.players[2].slots.push_back(models::CharacterSlot{"king"});
    state.players[3].slots.push_back(models::CharacterSlot{"thief"});

    std::vector<ScriptedStrategy> bots(4);
    auto strategyPtrs = asStrategyPointers(bots);
    turnManager.runTurnLoop(state, strategyPtrs);

    ASSERT_EQ(state.turnOrder.size(), 4u);
    EXPECT_EQ(state.turnOrder[0].characterId, "assassin");
    EXPECT_EQ(state.turnOrder[1].characterId, "thief");
    EXPECT_EQ(state.turnOrder[2].characterId, "king");
    EXPECT_EQ(state.turnOrder[3].characterId, "warlord");

    for (const auto& player : state.players) {
        EXPECT_EQ(player.gold, 4) << "player " << player.id << " should have collected gold exactly once";
        for (const auto& slot : player.slots) {
            EXPECT_TRUE(slot.hasCompletedTurn);
        }
    }
    EXPECT_EQ(state.phase, core::GamePhase::RoundStart);
    EXPECT_EQ(state.crownHolderIndex, 2) << "crown should transfer to whoever played King";
}

TEST(TurnManagerTest, AssassinSkipsVictimTurnEntirely) {
    core::GameData data = loadRealData();
    abilities::AbilityRegistry abilities;
    systems::CharacterSelectionSystem selection(data.rules, data.characters);
    systems::TurnManager turnManager(data.rules, data.characters, data.districts,
                                      data.rules.defaultCharacterCast, abilities, selection);

    core::GameState state;
    state.players.resize(2);
    state.players[0].id = 0;
    state.players[0].gold = 2;
    state.players[0].slots.push_back(models::CharacterSlot{"assassin"});
    state.players[1].id = 1;
    state.players[1].gold = 5;
    state.players[1].slots.push_back(models::CharacterSlot{"king"});

    std::vector<ScriptedStrategy> bots(2);
    bots[0].namedTarget = "king";
    auto strategyPtrs = asStrategyPointers(bots);
    turnManager.runTurnLoop(state, strategyPtrs);

    const auto& kingSlot = state.players[1].slots[0];
    EXPECT_TRUE(kingSlot.killed);
    EXPECT_TRUE(kingSlot.hasCompletedTurn);
    EXPECT_FALSE(kingSlot.resourceActionTaken) << "an assassinated character must not act at all";
    EXPECT_EQ(state.players[1].gold, 5) << "gold must be untouched - no resource action, no income";
    EXPECT_EQ(state.crownHolderIndex, 0) << "the crown must not transfer - King never got to act";
}

TEST(TurnManagerTest, ThiefStealsAllGoldExactlyWhenVictimIsRevealed) {
    core::GameData data = loadRealData();
    abilities::AbilityRegistry abilities;
    systems::CharacterSelectionSystem selection(data.rules, data.characters);
    systems::TurnManager turnManager(data.rules, data.characters, data.districts,
                                      data.rules.defaultCharacterCast, abilities, selection);

    core::GameState state;
    state.players.resize(2);
    state.players[0].id = 0;
    state.players[0].gold = 2;
    state.players[0].slots.push_back(models::CharacterSlot{"thief"});
    state.players[1].id = 1;
    state.players[1].gold = 5;
    state.players[1].slots.push_back(models::CharacterSlot{"king"});

    std::vector<ScriptedStrategy> bots(2);
    bots[0].namedTarget = "king";
    auto strategyPtrs = asStrategyPointers(bots);
    turnManager.runTurnLoop(state, strategyPtrs);

    // Thief (rank 2) resolves its own ability + resource action before King (rank 4) is
    // even revealed, so the theft is added on top of the Thief's own +2 gold income.
    EXPECT_EQ(state.players[0].gold, 2 + 2 + 5);
    // King still gets to act (robbed, not killed): starts the turn at 0 gold, gains 0
    // Noble income (empty city) and then collects its own +2.
    EXPECT_EQ(state.players[1].gold, 2);
    EXPECT_TRUE(state.players[1].slots[0].hasCompletedTurn);
    EXPECT_FALSE(state.players[1].slots[0].killed);
    EXPECT_EQ(state.crownHolderIndex, 1) << "King still took the crown despite being robbed";
    EXPECT_FALSE(state.pendingRobbery.has_value());
}

TEST(TurnManagerTest, GameEndTriggersOnTheBuildThatReachesCompletionSize) {
    core::GameData data = loadRealData();
    abilities::AbilityRegistry abilities;
    systems::CharacterSelectionSystem selection(data.rules, data.characters);
    systems::TurnManager turnManager(data.rules, data.characters, data.districts,
                                      data.rules.defaultCharacterCast, abilities, selection);

    core::GameState state;
    state.players.resize(4);  // completion size for 4 players is 7
    for (int i = 0; i < 4; ++i) {
        state.players[static_cast<std::size_t>(i)].id = i;
        state.players[static_cast<std::size_t>(i)].slots.push_back(models::CharacterSlot{"none"});
    }

    auto& hero = state.players[0];
    hero.gold = 10;
    hero.slots[0] = models::CharacterSlot{"merchant"};
    for (int i = 0; i < 6; ++i) {
        models::DistrictCard filler;
        filler.instanceId = 100 + i;
        filler.name = "Filler" + std::to_string(i);
        filler.type = models::DistrictType::Trade;
        filler.buildCost = 1;
        filler.isBuilt = true;
        hero.city.addDistrict(filler);
    }
    models::DistrictCard seventh;
    seventh.instanceId = 999;
    seventh.name = "Final District";
    seventh.type = models::DistrictType::Trade;
    seventh.buildCost = 1;
    hero.hand.push_back(seventh);

    std::vector<ScriptedStrategy> bots(4);
    bots[0].neverBuild = false;
    auto strategyPtrs = asStrategyPointers(bots);
    turnManager.runTurnLoop(state, strategyPtrs);

    EXPECT_EQ(hero.city.size(), 7u);
    EXPECT_TRUE(state.gameEndTriggered);
    EXPECT_EQ(state.gameEndTriggeredByPlayerIndex, 0);
    EXPECT_EQ(state.phase, core::GamePhase::GameEnd);
}

TEST(GameIntegrationTest, RunsSeveralRoundsThroughTheRealDraftWithoutViolatingInvariants) {
    core::GameData data = loadRealData();

    core::GameConfig config;
    config.rngSeed = 2024;
    config.characterCast = data.rules.defaultCharacterCast;
    config.uniqueDistrictCast = data.rules.defaultUniqueDistrictCast;
    for (int i = 0; i < 4; ++i) {
        core::PlayerConfig pc;
        pc.name = "Player" + std::to_string(i);
        config.players.push_back(pc);
    }

    std::vector<ScriptedStrategy> bots(4);
    auto strategyPtrs = asStrategyPointers(bots);

    std::unique_ptr<core::Game> game;
    auto created = core::Game::create(config, data, strategyPtrs, game);
    ASSERT_TRUE(created);
    ASSERT_NE(game, nullptr);

    for (int round = 0; round < 5; ++round) {
        game->runRound();
        // These bots never build, so the game can never legitimately end.
        ASSERT_FALSE(game->isGameOver());
        EXPECT_EQ(game->state().phase, core::GamePhase::RoundStart);
        EXPECT_GE(game->state().crownHolderIndex, 0);
        EXPECT_LT(game->state().crownHolderIndex, 4);

        for (const auto& player : game->state().players) {
            EXPECT_GE(player.gold, 0);
            for (const auto& slot : player.slots) {
                EXPECT_TRUE(slot.hasCompletedTurn);
            }
        }
    }

    auto scores = game->currentScores();
    EXPECT_EQ(scores.size(), 4u);
    for (const auto& breakdown : scores) {
        EXPECT_EQ(breakdown.total, breakdown.baseScore + breakdown.diversityBonus +
                                        breakdown.completionBonus + breakdown.uniqueDistrictBonus);
    }
}
