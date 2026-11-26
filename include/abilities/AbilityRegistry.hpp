#pragma once

#include <map>
#include <memory>
#include <string>

#include "abilities/ICharacterAbility.hpp"

namespace citadels::abilities {

// Maps character id -> ability implementation. New characters register here (Stage 4
// expands this beyond the base 8); the engine never special-cases a character id
// outside this registry + the AbilityContext it's given.
class AbilityRegistry {
public:
    AbilityRegistry();

    ICharacterAbility* find(const std::string& characterId) const {
        auto it = abilities_.find(characterId);
        return it == abilities_.end() ? nullptr : it->second.get();
    }

private:
    std::map<std::string, std::unique_ptr<ICharacterAbility>> abilities_;
};

} // namespace citadels::abilities
