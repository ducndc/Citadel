#include "cli/InputHandler.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace citadels::cli {

void clearScreen() {
    // ANSI clear + cursor-home. Every terminal we target (Linux/macOS consoles)
    // supports this; a terminal that doesn't just shows a couple of odd bytes
    // rather than failing.
    std::cout << "\033[2J\033[H" << std::flush;
}

namespace {

enum class ReadResult { Ok, BadInput, Eof, Quit };

std::string trimmedLower(const std::string& s) {
    std::size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    std::size_t end = s.find_last_not_of(" \t\r\n");
    std::string trimmed = s.substr(begin, end - begin + 1);
    std::transform(trimmed.begin(), trimmed.end(), trimmed.begin(),
                    [](unsigned char c) { return std::tolower(c); });
    return trimmed;
}

bool isQuitCommand(const std::string& line) {
    std::string lower = trimmedLower(line);
    return lower == "q" || lower == "quit" || lower == "exit";
}

// Line-based (not `cin >> value`) specifically so a non-numeric word like
// "quit" can be recognized instead of just rejected as a bad number.
ReadResult readOneInt(const std::string& prompt, int& value) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        // EOF (stdin closed, or none attached - e.g. a LAN server launched with
        // no terminal) must not become the same "try again" path as a bad
        // keystroke: without this check, every subsequent read keeps failing
        // the exact same way forever, spinning into an unbounded retry loop
        // that never blocks and never yields - it will peg a CPU core and
        // flood output until something else kills the process.
        return ReadResult::Eof;
    }
    if (isQuitCommand(line)) {
        return ReadResult::Quit;
    }
    try {
        std::size_t consumed = 0;
        value = std::stoi(line, &consumed);
        std::string rest = trimmedLower(line.substr(consumed));
        if (!rest.empty()) return ReadResult::BadInput; // e.g. "12abc"
        return ReadResult::Ok;
    } catch (const std::exception&) {
        return ReadResult::BadInput;
    }
}

} // namespace

int readMenuChoice(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        int value;
        ReadResult result = readOneInt(prompt, value);
        if (result == ReadResult::Quit) throw QuitRequested{};
        if (result == ReadResult::Eof) {
            std::cerr << "\nInput ended unexpectedly while waiting for a response. Exiting.\n";
            std::exit(1);
        }
        if (result == ReadResult::Ok && value >= minValue && value <= maxValue) {
            return value;
        }
        std::cout << "Please enter a number between " << minValue << " and " << maxValue
                   << " (or type 'quit' to leave).\n";
    }
}

int readMenuChoice(const std::string& prompt, int minValue, int maxValue, const i18n::Translator& translator) {
    while (true) {
        int value;
        ReadResult result = readOneInt(prompt, value);
        if (result == ReadResult::Quit) throw QuitRequested{};
        if (result == ReadResult::Eof) {
            std::cerr << "\nInput ended unexpectedly while waiting for a response. Exiting.\n";
            std::exit(1);
        }
        if (result == ReadResult::Ok && value >= minValue && value <= maxValue) {
            return value;
        }
        std::cout << translator.tr("Please enter a number between ") << minValue << translator.tr(" and ")
                   << maxValue << translator.tr(" (or type 'quit' to leave).") << "\n";
    }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
        line.pop_back();
    }
    return line;
}

void HotseatSession::ensureActive(int playerId, const std::string& playerName) {
    if (solo_) {
        clearScreen();
        return;
    }
    if (!first_ && playerId == activePlayerId_) {
        return;
    }
    clearScreen();
    std::cout << "========================================\n";
    std::cout << translator_.tr("  Pass the device to ") << playerName
               << translator_.tr(".\n  Press Enter once only they can see the screen.\n");
    std::cout << "========================================\n";
    std::cin.get();
    clearScreen();
    activePlayerId_ = playerId;
    first_ = false;
}

} // namespace citadels::cli
