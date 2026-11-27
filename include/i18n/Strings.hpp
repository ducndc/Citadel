#pragma once

#include <string>
#include <unordered_map>

#include "core/Language.hpp"

namespace citadels::i18n {

// A loaded CLI string catalog for one language, built once at startup from
// config/strings.json and then queried on every render. tr() never fails: an
// untranslated or unknown key comes back unchanged, so a missing entry in
// strings.json (or a missing/malformed file entirely) degrades to English
// rather than breaking the UI - this is presentation polish, not core gameplay,
// so it must never be the thing that crashes a game.
//
// Every lookup is keyed by the exact English string used at the call site - see
// config/strings.json's $comment. This keeps translation entirely out of
// core/systems/abilities (which keep emitting plain English, their stable
// "key" form) and inside the CLI layer alone.
class Translator {
public:
    Translator(core::Language language, const std::string& configDir);

    std::string tr(const std::string& english) const;

    core::Language language() const { return language_; }

private:
    core::Language language_;
    std::unordered_map<std::string, std::string> table_; // english -> translated
};

} // namespace citadels::i18n
