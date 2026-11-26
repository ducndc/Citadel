#include "abilities/ThiefAbility.hpp"

namespace citadels::abilities {

using core::Decision;
using core::DecisionKind;
using core::DecisionOption;
using core::DecisionRequest;

void ThiefAbility::resolve(AbilityContext& ctx) {
    int myRank = ctx.rankOf(ctx.actingSlot().characterId);

    std::vector<DecisionOption> options;
    for (const auto& id : ctx.characterCast) {
        if (id == ctx.actingSlot().characterId) continue;
        if (ctx.rankOf(id) <= myRank) continue;
        if (ctx.rankOf(id) == 1) continue;  // cannot rob rank 1
        if (ctx.state.killedCharacterId && *ctx.state.killedCharacterId == id) continue;
        const auto* def = ctx.characters.find(id);
        options.push_back(DecisionOption{id, def ? def->name : id});
    }
    if (options.empty()) return;

    DecisionRequest request{DecisionKind::ChooseCharacterTarget, "Name a character to rob", options, true};
    Decision decision = ctx.actingProvider().decide(ctx.viewFor(ctx.playerIndex), request);
    if (decision.declined) return;

    ctx.state.pendingRobbery = core::GameState::PendingRobbery{ctx.playerIndex, decision.single()};
}

} // namespace citadels::abilities
