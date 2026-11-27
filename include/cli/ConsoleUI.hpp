#pragma once

#include <string>
#include <vector>

#include "cli/InputHandler.hpp"
#include "core/GameData.hpp"
#include "core/IPlayerStrategy.hpp"
#include "i18n/Strings.hpp"

namespace citadels::cli {

// The human-backed IPlayerStrategy: every decision is a numbered terminal menu built
// generically from the DecisionRequest's prompt/options, so it needs no per-ability
// special-casing - a new ability class works here automatically as long as it fills
// in a readable prompt and option labels (which all of them do; see AbilityContext).
// `translator` is applied to every literal piece of chrome this class prints
// (DecisionRequest prompts and option labels included) - see i18n/Strings.hpp.
class ConsoleStrategy : public core::IPlayerStrategy {
public:
    ConsoleStrategy(int playerId, std::string playerName, HotseatSession& session,
                     const core::CharacterCatalog& characters, const i18n::Translator& translator);

    std::string chooseCharacter(const core::GameView& view, const std::vector<std::string>& offered) override;
    core::Action chooseAction(const core::GameView& view) override;
    core::Decision decide(const core::GameView& view, const core::DecisionRequest& request) override;
    void notify(const core::GameView& view, core::NoticeKind kind, int amount) override;

private:
    int playerId_;
    std::string playerName_;
    HotseatSession& session_;
    const core::CharacterCatalog& characters_;
    const i18n::Translator& translator_;

    // Round number, crown holder, and a per-player row (gold, district count,
    // hand size, and - once revealed this round - which character they're
    // playing) for every player including the viewer. All of this is public
    // information under GameView's own redaction rules, so showing it to
    // everyone at every decision point (including during the draft, before
    // anyone has even picked a character) is always safe.
    void printPlayerStatusTable(const core::GameView& view) const;
    void printStatusHeader(const core::GameView& view) const;
};

} // namespace citadels::cli
