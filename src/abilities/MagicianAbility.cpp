#include "abilities/MagicianAbility.hpp"

#include <algorithm>

namespace citadels::abilities {

using core::Decision;
using core::DecisionKind;
using core::DecisionOption;
using core::DecisionRequest;

void MagicianAbility::resolve(AbilityContext& ctx) {
    std::vector<DecisionOption> modeOptions{{"exchange", "Exchange hand with another player"},
                                             {"discard", "Discard cards to draw replacements"}};
    DecisionRequest modeRequest{DecisionKind::Custom, "Use Magician ability?", modeOptions, true, false};
    Decision modeDecision = ctx.actingProvider().decide(ctx.viewFor(ctx.playerIndex), modeRequest);
    if (modeDecision.declined) return;

    auto& me = ctx.actingPlayer();

    if (modeDecision.single() == "exchange") {
        std::vector<DecisionOption> playerOptions;
        for (const auto& p : ctx.state.players) {
            if (p.id == ctx.playerIndex) continue;
            playerOptions.push_back(DecisionOption{std::to_string(p.id), p.name});
        }
        if (playerOptions.empty()) return;
        DecisionRequest targetRequest{DecisionKind::ChoosePlayerTarget, "Exchange hands with whom?",
                                       playerOptions, false, false};
        Decision targetDecision = ctx.actingProvider().decide(ctx.viewFor(ctx.playerIndex), targetRequest);
        int otherId = std::stoi(targetDecision.single());
        std::swap(me.hand, ctx.state.player(otherId).hand);
        return;
    }

    // "discard" mode: choose any subset of hand cards to discard & replace.
    std::vector<DecisionOption> cardOptions;
    for (std::size_t i = 0; i < me.hand.size(); ++i) {
        cardOptions.push_back(DecisionOption{std::to_string(i), me.hand[i].name});
    }
    if (cardOptions.empty()) return;
    DecisionRequest discardRequest{DecisionKind::ChooseOwnHandCard, "Discard which cards?", cardOptions,
                                    true, true};
    Decision discardDecision = ctx.actingProvider().decide(ctx.viewFor(ctx.playerIndex), discardRequest);
    if (discardDecision.declined || discardDecision.chosenOptionIds.empty()) return;

    std::vector<std::size_t> indices;
    for (const auto& s : discardDecision.chosenOptionIds) indices.push_back(std::stoul(s));
    std::sort(indices.begin(), indices.end(), std::greater<>());

    int discarded = 0;
    for (auto idx : indices) {
        if (idx >= me.hand.size()) continue;
        ctx.state.districtDeck.returnToBottom(me.hand[idx]);
        me.hand.erase(me.hand.begin() + static_cast<long>(idx));
        ++discarded;
    }
    auto drawn = ctx.state.districtDeck.draw(static_cast<std::size_t>(discarded));
    for (auto& card : drawn) me.hand.push_back(card);
}

} // namespace citadels::abilities
