#pragma once

#include <functional>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

namespace citadels::core {

struct DistrictBuiltEvent {
    int playerId;
    int districtInstanceId;
    std::string districtName;
    std::string effectKey;  // empty for basic districts
    int cost;
    bool paidWithGold;  // false if built via alternate payment (destroy/cards)
};

struct ResourceGatheredEvent {
    int playerId;
    bool tookGold;  // false => drew cards
};

struct TurnStartedEvent {
    int playerId;
    std::string characterId;
};

struct TurnEndedEvent {
    int playerId;
    std::string characterId;
};

struct CharacterRevealedEvent {
    int playerId;
    std::string characterId;
    int rank;
};

struct PlayerKilledEvent {
    int playerId;
    std::string characterId;
};

struct PlayerBewitchedEvent {
    int victimPlayerId;
    std::string victimCharacterId;
    int witchPlayerId;
};

// Minimal synchronous, in-process publish/subscribe bus. Reactive district effects
// (Tax Collector, Great Wall, Museum, Park, Poor House, Alchemist) subscribe once at
// game setup instead of being special-cased inside TurnManager.
class EventBus {
public:
    template <typename EventT>
    using Handler = std::function<void(const EventT&)>;

    template <typename EventT>
    void subscribe(Handler<EventT> handler) {
        auto& list = handlers<EventT>();
        list.push_back(std::move(handler));
    }

    template <typename EventT>
    void publish(const EventT& event) {
        for (auto& handler : handlers<EventT>()) {
            handler(event);
        }
    }

    void clear() {
        districtBuilt_.clear();
        resourceGathered_.clear();
        turnStarted_.clear();
        turnEnded_.clear();
        characterRevealed_.clear();
        playerKilled_.clear();
        playerBewitched_.clear();
    }

private:
    template <typename EventT>
    std::vector<Handler<EventT>>& handlers();

    std::vector<Handler<DistrictBuiltEvent>> districtBuilt_;
    std::vector<Handler<ResourceGatheredEvent>> resourceGathered_;
    std::vector<Handler<TurnStartedEvent>> turnStarted_;
    std::vector<Handler<TurnEndedEvent>> turnEnded_;
    std::vector<Handler<CharacterRevealedEvent>> characterRevealed_;
    std::vector<Handler<PlayerKilledEvent>> playerKilled_;
    std::vector<Handler<PlayerBewitchedEvent>> playerBewitched_;
};

template <> inline std::vector<EventBus::Handler<DistrictBuiltEvent>>& EventBus::handlers() { return districtBuilt_; }
template <> inline std::vector<EventBus::Handler<ResourceGatheredEvent>>& EventBus::handlers() { return resourceGathered_; }
template <> inline std::vector<EventBus::Handler<TurnStartedEvent>>& EventBus::handlers() { return turnStarted_; }
template <> inline std::vector<EventBus::Handler<TurnEndedEvent>>& EventBus::handlers() { return turnEnded_; }
template <> inline std::vector<EventBus::Handler<CharacterRevealedEvent>>& EventBus::handlers() { return characterRevealed_; }
template <> inline std::vector<EventBus::Handler<PlayerKilledEvent>>& EventBus::handlers() { return playerKilled_; }
template <> inline std::vector<EventBus::Handler<PlayerBewitchedEvent>>& EventBus::handlers() { return playerBewitched_; }

} // namespace citadels::core
