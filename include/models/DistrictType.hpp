#pragma once

#include <string>

namespace citadels::models {

enum class DistrictType {
    Noble,
    Religious,
    Trade,
    Military,
    Unique
};

DistrictType districtTypeFromString(const std::string& s);
const char* toString(DistrictType type);

} // namespace citadels::models
