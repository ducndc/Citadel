#pragma once

#include "core/GameConfig.hpp"
#include "core/GameData.hpp"
#include "core/GameState.hpp"
#include "core/Result.hpp"

namespace citadels::systems {

core::VoidResult<core::ConfigError> validateConfig(const core::GameConfig& config,
                                                    const core::GameData& data);

// Builds the initial GameState: shuffles & deals the district deck, gives starting
// gold, assigns the crown to player 0 ("oldest player" is a setup-time choice left to
// the caller/CLI, which can permute `config.players` before calling this).
// Precondition: validateConfig(config, data) succeeded.
core::GameState initializeGame(const core::GameConfig& config, const core::GameData& data);

} // namespace citadels::systems
