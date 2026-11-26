#pragma once

#include <algorithm>
#include <deque>
#include <optional>
#include <random>
#include <vector>

namespace citadels::models {

// Generic shuffled draw pile used for both the district deck and the per-round
// character deck. Draws come from the front; returned cards go to the back (bottom).
template <typename T>
class Deck {
public:
    explicit Deck(std::vector<T> cards = {}) : cards_(cards.begin(), cards.end()) {}

    void shuffle(std::mt19937& rng) {
        std::vector<T> tmp(cards_.begin(), cards_.end());
        std::shuffle(tmp.begin(), tmp.end(), rng);
        cards_.assign(tmp.begin(), tmp.end());
    }

    std::optional<T> draw() {
        if (cards_.empty()) return std::nullopt;
        T front = cards_.front();
        cards_.pop_front();
        return front;
    }

    std::vector<T> draw(std::size_t count) {
        std::vector<T> drawn;
        drawn.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            auto card = draw();
            if (!card) break;
            drawn.push_back(*card);
        }
        return drawn;
    }

    void returnToBottom(const T& card) { cards_.push_back(card); }
    void addToTop(const T& card) { cards_.push_front(card); }

    std::size_t size() const { return cards_.size(); }
    bool empty() const { return cards_.empty(); }

private:
    std::deque<T> cards_;
};

} // namespace citadels::models
