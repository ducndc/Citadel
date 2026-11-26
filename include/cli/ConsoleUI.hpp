#pragma once

#include <string>
#include <vector>

#include "cli/InputHandler.hpp"
#include "core/GameData.hpp"
#include "core/IPlayerStrategy.hpp"

namespace citadels::cli {

// The human-backed IPlayerStrategy: every decision is a numbered terminal menu built
// generically from the DecisionRequest's prompt/options, so it needs no per-ability
// special-casing - a new ability class works here automatically as long as it fills
// in a readable prompt and option labels (which all of them do; see AbilityContext).
class ConsoleStrategy : public core::IPlayerStrategy {
public:
    ConsoleStrategy(int playerId, std::string playerName, HotseatSession& session,
                     const core::CharacterCatalog& characters);

    std::string chooseCharacter(const core::GameView& view, const std::vector<std::string>& offered) override;
    core::Action chooseAction(const core::GameView& view) override;
    core::Decision decide(const core::GameView& view, const core::DecisionRequest& request) override;

private:
    int playerId_;
    std::string playerName_;
    HotseatSession& session_;
    const core::CharacterCatalog& characters_;

    void printStatusHeader(const core::GameView& view) const;
};

} // namespace citadels::cli
