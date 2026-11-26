#pragma once

#include <string>

namespace citadels::cli {

void clearScreen();

// Prompts (retrying on bad input) until the user enters an integer in
// [minValue, maxValue], inclusive.
int readMenuChoice(const std::string& prompt, int minValue, int maxValue);

// Prompts once and returns the trimmed line typed (may be empty).
std::string readLine(const std::string& prompt);

// Shared across every ConsoleStrategy in a hotseat game: tracks whose screen is
// currently showing so that switching to a different player's turn or draft pick
// triggers exactly one "pass the device" gate - not one per question asked during
// that same turn. This is the only thing standing between a hotseat game and
// accidentally showing one player's hand to the next.
class HotseatSession {
public:
    void ensureActive(int playerId, const std::string& playerName);

private:
    int activePlayerId_ = -1;
    bool first_ = true;
};

} // namespace citadels::cli
