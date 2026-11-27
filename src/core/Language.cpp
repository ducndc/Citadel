#include "core/Language.hpp"

#include <algorithm>
#include <cctype>

namespace citadels::core {

Language languageFromCode(const std::string& code) {
    std::string lower = code;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return std::tolower(c); });
    if (lower == "vi" || lower == "vietnamese") return Language::Vietnamese;
    return Language::English;
}

} // namespace citadels::core
