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

int readMenuChoice(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        std::cout << prompt;
        int value;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            if (value >= minValue && value <= maxValue) {
                return value;
            }
        } else {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        std::cout << "Please enter a number between " << minValue << " and " << maxValue << ".\n";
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
    std::cout << "  Pass the device to " << playerName << ".\n";
    std::cout << "  Press Enter once only they can see the screen.\n";
    std::cout << "========================================\n";
    std::cin.get();
    clearScreen();
    activePlayerId_ = playerId;
    first_ = false;
}

} // namespace citadels::cli
