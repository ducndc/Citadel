#include "models/DistrictType.hpp"

#include <stdexcept>

namespace citadels::models {

DistrictType districtTypeFromString(const std::string& s) {
    if (s == "Noble") return DistrictType::Noble;
    if (s == "Religious") return DistrictType::Religious;
    if (s == "Trade") return DistrictType::Trade;
    if (s == "Military") return DistrictType::Military;
    if (s == "Unique") return DistrictType::Unique;
    throw std::invalid_argument("Unknown district type: " + s);
}

const char* toString(DistrictType type) {
    switch (type) {
        case DistrictType::Noble: return "Noble";
        case DistrictType::Religious: return "Religious";
        case DistrictType::Trade: return "Trade";
        case DistrictType::Military: return "Military";
        case DistrictType::Unique: return "Unique";
    }
    return "Unknown";
}

} // namespace citadels::models
