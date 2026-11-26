#pragma once

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "models/DistrictCard.hpp"
#include "models/DistrictType.hpp"

namespace citadels::models {

// Resolves what type a built district should count as for a type-counting ability
// (e.g. King counting Noble districts). Districts with no override just report their
// own `type`; School of Magic / Haunted Quarter delegate to a player-chosen override,
// supplied by the caller (systems layer) rather than hardcoded here.
using DistrictTypeResolver = std::function<DistrictType(const DistrictCard&)>;

class City {
public:
    void addDistrict(DistrictCard card) { districts_.push_back(std::move(card)); }

    bool removeByInstanceId(int instanceId) {
        auto it = std::find_if(districts_.begin(), districts_.end(),
                                [&](const DistrictCard& d) { return d.instanceId == instanceId; });
        if (it == districts_.end()) return false;
        districts_.erase(it);
        return true;
    }

    bool hasDistrictNamed(const std::string& name) const {
        return std::any_of(districts_.begin(), districts_.end(),
                            [&](const DistrictCard& d) { return d.name == name; });
    }

    int countByType(DistrictType type, const DistrictTypeResolver& resolver) const {
        int count = 0;
        for (const auto& d : districts_) {
            if (resolver(d) == type) ++count;
        }
        return count;
    }

    int totalBuildCost() const {
        int total = 0;
        for (const auto& d : districts_) total += d.buildCost;
        return total;
    }

    // Number of districts, with Monument (effectKey countsAsTwoDistrictsCappedBuild)
    // counting as 2 toward the completed-city threshold.
    int effectiveSizeForCompletion() const {
        int total = 0;
        for (const auto& d : districts_) {
            total += (d.effectKey == "countsAsTwoDistrictsCappedBuild") ? 2 : 1;
        }
        return total;
    }

    std::size_t size() const { return districts_.size(); }
    const std::vector<DistrictCard>& districts() const { return districts_; }
    std::vector<DistrictCard>& districts() { return districts_; }

    bool hasUniqueDistrict(const std::string& uniqueId) const {
        return std::any_of(districts_.begin(), districts_.end(),
                            [&](const DistrictCard& d) { return d.uniqueId == uniqueId; });
    }

    int countUniqueDistricts(const DistrictTypeResolver& resolver) const {
        return countByType(DistrictType::Unique, resolver);
    }

    std::optional<std::reference_wrapper<DistrictCard>> findByInstanceId(int instanceId) {
        for (auto& d : districts_) {
            if (d.instanceId == instanceId) return std::ref(d);
        }
        return std::nullopt;
    }

private:
    std::vector<DistrictCard> districts_;
};

} // namespace citadels::models
