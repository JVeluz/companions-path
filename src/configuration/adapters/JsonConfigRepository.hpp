#pragma once

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

#include "configuration/ports/ConfigRepository.hpp"

namespace CompanionsPath
{
    class JsonConfigRepository final : public ConfigRepository
    {
    private:
        std::filesystem::path _filePath;

    public:
        explicit JsonConfigRepository(
            std::filesystem::path filePath = "Data/SKSE/Plugins/CompanionsPath/config.json")
            : _filePath(std::move(filePath))
        {}

        Config load() const override
        {
            std::ifstream input(_filePath);
            if (!input.is_open()) {
                if (!std::filesystem::exists(_filePath)) {
                    return {};
                }
                throw std::runtime_error("JsonConfigRepository: failed to open config: " + _filePath.string());
            }

            const nlohmann::json document = nlohmann::json::parse(input);
            if (!document.is_object()) {
                throw std::runtime_error("JsonConfigRepository: config must be a JSON object: " + _filePath.string());
            }

            Config config;
            if (const auto it = document.find("Language"); it != document.end()) {
                config.language = it->get<std::string>();
            }
            if (const auto it = document.find("Profile"); it != document.end()) {
                config.profileName = it->get<std::string>();
            }
            return config;
        }

        void save(Config config) const override
        {
            const auto directory = _filePath.parent_path();
            if (!directory.empty()) {
                std::filesystem::create_directories(directory);
            }

            std::ofstream output(_filePath, std::ios::trunc);
            if (!output.is_open()) {
                throw std::runtime_error("JsonConfigRepository: failed to open config for saving: " + _filePath.string());
            }

            output << nlohmann::json{
                { "Language", config.language },
                { "Profile", config.profileName }
            }.dump(4) << '\n';
            output.flush();
            if (!output) {
                throw std::runtime_error("JsonConfigRepository: failed to write config: " + _filePath.string());
            }
        }
    };
}