#pragma once

#include <exception>
#include <string>

#include "i18n/Strings.hpp"

namespace citadels::cli {

// Thrown by readMenuChoice when the player types "quit"/"exit" (case-insensitive)
// instead of a menu number. Deliberately uncaught by anything in cli/ or net/ -
// it is meant to unwind all the way up through TurnManager/Game to a single
// catch in main(), which is the only place that knows how to end each of the
// three run modes (hotseat/server/client) gracefully.
struct QuitRequested : std::exception {
    const char* what() const noexcept override { return "The player chose to quit."; }
};

void clearScreen();

// Prompts (retrying on bad input) until the user enters an integer in
// [minValue, maxValue], inclusive, or throws QuitRequested if they type
// "quit"/"exit" instead. The retry message is always English - this overload is
// for the handful of prompts asked before a language has been chosen yet (there
// is nothing to translate with).
int readMenuChoice(const std::string& prompt, int minValue, int maxValue);

// Same, but with the retry message run through `translator` - used for every
// in-game prompt once a language has been selected.
int readMenuChoice(const std::string& prompt, int minValue, int maxValue, const i18n::Translator& translator);

// Prompts once and returns the trimmed line typed (may be empty).
std::string readLine(const std::string& prompt);

// Shared across every ConsoleStrategy in a hotseat game: tracks whose screen is
// currently showing so that switching to a different player's turn or draft pick
// triggers exactly one "pass the device" gate - not one per question asked during
// that same turn. This is the only thing standing between a hotseat game and
// accidentally showing one player's hand to the next.
//
// A LAN client reuses the exact same ConsoleStrategy class for its one local
// player (see net client mode in main.cpp), where there is nothing to "pass" -
// construct the session with `solo = true` there: it still clears the screen
// before every prompt, but skips the "pass the device, press Enter" gate and the
// wait on it, since this terminal only ever belongs to one player anyway. In
// that case `translator` is never consulted (nothing to translate) and can be
// anything.
class HotseatSession {
public:
    explicit HotseatSession(const i18n::Translator& translator, bool solo = false)
        : translator_(translator), solo_(solo) {}
    void ensureActive(int playerId, const std::string& playerName);

private:
    const i18n::Translator& translator_;
    bool solo_;
    int activePlayerId_ = -1;
    bool first_ = true;
};

} // namespace citadels::cli
