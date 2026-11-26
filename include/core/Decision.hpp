#pragma once

#include <string>
#include <vector>

namespace citadels::core {

struct GameView;

struct DecisionOption {
    std::string id;     // stable id (e.g. a character id, player id as string, hand index as string)
    std::string label;  // human-readable, for CLI prompts
};

enum class DecisionKind {
    ChooseCharacterTarget,
    ChoosePlayerTarget,
    ChooseDistrictTypeTarget,
    ChooseOwnHandCard,
    ChooseOwnCityDistrict,
    ChooseOtherCityDistrict,
    ChooseYesNo,
    ChooseDistrictTypeDeclare,  // School of Magic / Haunted Quarter
    ChooseResourceSplit,        // Abbot: how many gold vs cards
    Custom
};

struct DecisionRequest {
    DecisionKind kind;
    std::string prompt;
    std::vector<DecisionOption> options;
    bool optional = true;     // if true, the strategy may decline (ability not used)
    bool allowMultiple = false;  // if true, 0..N options may be chosen (e.g. Magician's discard)
};

struct Decision {
    bool declined = false;
    std::vector<std::string> chosenOptionIds;

    static Decision decline() { return Decision{true, {}}; }
    static Decision choose(std::string optionId) { return Decision{false, {std::move(optionId)}}; }
    static Decision chooseMany(std::vector<std::string> optionIds) {
        return Decision{false, std::move(optionIds)};
    }
    const std::string& single() const { return chosenOptionIds.front(); }
};

// Implemented by every player-controlling entity (human CLI prompt, Easy/Normal/Hard
// AI). The only way engine code (abilities/TurnManager) asks a player for input -
// always via a GameView, never a raw GameState.
class IDecisionProvider {
public:
    virtual ~IDecisionProvider() = default;
    virtual Decision decide(const GameView& view, const DecisionRequest& request) = 0;
};

} // namespace citadels::core
