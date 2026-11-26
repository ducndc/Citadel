#include "abilities/AssassinAbility.hpp"

namespace citadels::abilities {

using core::Decision;
using core::DecisionKind;
using core::DecisionOption;
using core::DecisionRequest;

void AssassinAbility::resolve(AbilityContext& ctx) {
    int myRank = ctx.rankOf(ctx.actingSlot().characterId);

    std::vector<DecisionOption> options;
    for (const auto& id : ctx.characterCast) {
        if (id == ctx.actingSlot().characterId) continue;
        if (ctx.rankOf(id) <= myRank) continue;  // already-called ranks can't be meaningfully targeted
        const auto* def = ctx.characters.find(id);
        options.push_back(DecisionOption{id, def ? def->name : id});
    }
    if (options.empty()) return;

    DecisionRequest request{DecisionKind::ChooseCharacterTarget,
                             "Name a character to assassinate", options, true};
    Decision decision = ctx.actingProvider().decide(ctx.viewFor(ctx.playerIndex), request);
    if (decision.declined) return;

    ctx.state.killedCharacterId = decision.single();
}

} // namespace citadels::abilities
