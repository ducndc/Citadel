#include "cli/InputHandler.hpp"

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

bool readOneInt(const std::string& prompt, int& value) {
    std::cout << prompt;
    if (std::cin >> value) {
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return true;
    }
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return false;
}

} // namespace

int readMenuChoice(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        int value;
        if (readOneInt(prompt, value) && value >= minValue && value <= maxValue) {
            return value;
        }
        std::cout << "Please enter a number between " << minValue << " and " << maxValue << ".\n";
    }
}

int readMenuChoice(const std::string& prompt, int minValue, int maxValue, const i18n::Translator& translator) {
    while (true) {
        int value;
        if (readOneInt(prompt, value) && value >= minValue && value <= maxValue) {
            return value;
        }
        std::cout << translator.tr("Please enter a number between ") << minValue << translator.tr(" and ")
                   << maxValue << translator.tr(".") << "\n";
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
