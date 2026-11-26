#include "abilities/WarlordAbility.hpp"

#include <algorithm>
#include <sstream>

namespace citadels::abilities {

using core::Decision;
using core::DecisionKind;
using core::DecisionOption;
using core::DecisionRequest;

void WarlordAbility::resolve(AbilityContext& ctx) {
    auto& me = ctx.actingPlayer();
    me.gold += me.city.countByType(models::DistrictType::Military, resolveEffectiveType);

    int completionSize = ctx.rules.cityCompletionSize(static_cast<int>(ctx.state.players.size()));

    std::vector<DecisionOption> options;
    for (const auto& player : ctx.state.players) {
        if (player.id == ctx.state.rank8ProtectedPlayerIndex) continue;
        if (player.city.effectiveSizeForCompletion() >= completionSize) continue;  // completed city
        for (const auto& d : player.city.districts()) {
            if (d.effectKey == "immuneToRank8") continue;
            std::ostringstream id;
            id << player.id << ':' << d.instanceId;
            std::ostringstream label;
            label << player.name << ": " << d.name << " (cost " << d.buildCost << ", destroy for "
                  << std::max(0, d.buildCost - 1) << ")";
            options.push_back(DecisionOption{id.str(), label.str()});
        }
    }
    if (options.empty()) return;

    DecisionRequest request{DecisionKind::ChooseOtherCityDistrict, "Destroy which district?", options,
                             true, false};
    Decision decision = ctx.actingProvider().decide(ctx.viewFor(ctx.playerIndex), request);
    if (decision.declined) return;

    std::string choice = decision.single();
    auto sep = choice.find(':');
    int targetPlayerId = std::stoi(choice.substr(0, sep));
    int instanceId = std::stoi(choice.substr(sep + 1));

    auto& targetPlayer = ctx.state.player(targetPlayerId);
    auto found = targetPlayer.city.findByInstanceId(instanceId);
    if (!found) return;
    int cost = std::max(0, found->get().buildCost - 1);
    if (me.gold < cost) return;

    me.gold -= cost;
    auto destroyed = found->get();
    targetPlayer.city.removeByInstanceId(instanceId);
    ctx.state.districtDeck.returnToBottom(destroyed);
}

} // namespace citadels::abilities
