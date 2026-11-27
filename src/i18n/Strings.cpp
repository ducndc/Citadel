#include "i18n/Strings.hpp"

#include <fstream>

#include <nlohmann/json.hpp>

namespace citadels::i18n {

Translator::Translator(core::Language language, const std::string& configDir) : language_(language) {
    if (language_ == core::Language::English) return;

    try {
        std::ifstream in(configDir + "/strings.json");
        if (!in.is_open()) return;
        nlohmann::json j;
        in >> j;
        for (auto it = j.at("strings").begin(); it != j.at("strings").end(); ++it) {
            if (it.value().contains("vi")) {
                table_[it.key()] = it.value().at("vi").get<std::string>();
            }
        }
    } catch (const std::exception&) {
        table_.clear();
    }
}

std::string Translator::tr(const std::string& english) const {
    if (language_ == core::Language::English) return english;
    auto it = table_.find(english);
    return it != table_.end() ? it->second : english;
}

} // namespace citadels::i18n
