// AI

#pragma once

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

#include <SKSE/SKSE.h>

#include "languages/ports/LanguageRepository.hpp"

namespace CompanionsPath
{
    class JsonLanguageRepository : public LanguageRepository
    {
    private:
        std::filesystem::path _baseDirectory;
        mutable std::unordered_map<std::string, std::unordered_map<std::string, std::string>> _cache;

        void loadLanguageFile(const std::string& language) const
        {
            auto& translations = _cache[language];

            std::filesystem::path filePath = _baseDirectory / (language + ".json");
            if (!std::filesystem::exists(filePath)) {
                SKSE::log::warn("JsonLanguageRepository: language file not found '{}'", filePath.string());
                return;
            }

            std::ifstream file(filePath);
            if (!file.is_open()) {
                SKSE::log::error("JsonLanguageRepository: failed to open language file '{}'", filePath.string());
                return;
            }

            try {
                nlohmann::json data = nlohmann::json::parse(file);
                if (!data.is_object()) {
                    SKSE::log::error("JsonLanguageRepository: language file must contain an object '{}'", filePath.string());
                    return;
                }

                for (const auto& [jsonKey, jsonValue] : data.items()) {
                    if (jsonValue.is_string()) {
                        translations[jsonKey] = jsonValue.get<std::string>();
                    }
                }
            } catch (const nlohmann::json::exception& error) {
                SKSE::log::error(
                    "JsonLanguageRepository: invalid language file '{}': {}",
                    filePath.string(),
                    error.what());
            }
        }
    public:
        explicit JsonLanguageRepository(
            std::filesystem::path baseDirectory = "Data/SKSE/plugins/CompanionsPath/languages")
            : _baseDirectory(std::move(baseDirectory))
        {}

        std::string get(std::string language, std::string key) const override
        {
            if (!_cache.contains(language)) {
                loadLanguageFile(language);
            }

            const auto& translations = _cache[language];
            if (auto it = translations.find(key); it != translations.end()) {
                return it->second;
            }

            return key;
        }

        void clearCache()
        {
            _cache.clear();
        }
    };
}