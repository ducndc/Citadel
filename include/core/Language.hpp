#pragma once

#include <string>

namespace citadels::core {

// The display language for character/district names and summaries (selected at
// GameData::loadFromDirectory time) and for CLI chrome/prompts (see
// i18n::tr in include/i18n/Strings.hpp). English remains the canonical form
// everywhere internally - ids, effect keys, and config field names are never
// translated, only the few fields meant for a human to read.
enum class Language { English, Vietnamese };

// "en"/"vi" (case-insensitive), defaulting to English for anything else rather
// than rejecting an unrecognized choice.
Language languageFromCode(const std::string& code);

} // namespace citadels::core
