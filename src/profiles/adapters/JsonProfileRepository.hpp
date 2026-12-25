#pragma once

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

#include "../ports/ProfileRepository.hpp"

namespace nlohmann
{
    template <typename T>
    struct adl_serializer<std::optional<T>>
    {
        static void to_json(json& j, const std::optional<T>& opt)
        {
            j = opt ? json(*opt) : json(nullptr);
        }

        static void from_json(const json& j, std::optional<T>& opt)
        {
            opt = j.is_null() ? std::nullopt : std::optional<T>(j.get<T>());
        }
    };
}

namespace CompanionsPath
{
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ActorProfilePatch::StatPatch, valuePerPoint, maxValue, baseValue)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ActorProfilePatch::StatGroupPatch, pointsPerLevel, items)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ActorProfilePatch::PerkGroupPatch, pointsPerLevel, items)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ActorProfilePatch::AbilityGroupPatch, maxActive, items)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ActorProfilePatch, reset, syncLevelWithPlayer, levelMultiplier, minLevel, maxLevel, stats, perks, abilities)
    NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Profile, base, overrides)

    class JsonProfileRepository final : public ProfileRepository
    {
    private:
        struct CachedDocument
        {
            std::filesystem::file_time_type lastWriteTime{};
            Profile profile;
        };

        std::filesystem::path _baseDirectory;
        mutable std::map<std::string, CachedDocument> _cache;
        std::function<void(const std::string&)> _errorLogger;

        std::filesystem::path _path(const std::string& name) const
        {
            return _baseDirectory / ((name.empty() ? "default" : name) + ".json");
        }

        static void _removeNullValues(nlohmann::json& value)
        {
            if (value.is_object()) {
                for (auto it = value.begin(); it != value.end();) {
                    if (it.value().is_null()) {
                        it = value.erase(it);
                    } else {
                        _removeNullValues(it.value());
                        ++it;
                    }
                }
            } else if (value.is_array()) {
                for (auto& item : value) {
                    _removeNullValues(item);
                }
            }
        }

        static void _roundFloatValuesToTwoDecimals(nlohmann::json& value)
        {
            if (value.is_number_float()) {
                value = std::round(value.get<double>() * 100.0) / 100.0;
            } else if (value.is_object()) {
                for (auto& [_, item] : value.items()) {
                    _roundFloatValuesToTwoDecimals(item);
                }
            } else if (value.is_array()) {
                for (auto& item : value) {
                    _roundFloatValuesToTwoDecimals(item);
                }
            }
        }

    public:
        explicit JsonProfileRepository(
            std::filesystem::path baseDirectory = "Data/SKSE/Plugins/CompanionsPath/profiles") noexcept
            : _baseDirectory(std::move(baseDirectory))
        {}

        void setErrorLogger(std::function<void(const std::string&)> logger)
        {
            _errorLogger = std::move(logger);
        }

        std::vector<std::string> getProfilesName() const override
        {
            std::vector<std::string> names;
            std::error_code error;

            if (!std::filesystem::exists(_baseDirectory, error) || !std::filesystem::is_directory(_baseDirectory, error)) {
                return names;
            }

            for (const auto& entry : std::filesystem::directory_iterator(_baseDirectory, error)) {
                if (error) {
                    break;
                }

                std::error_code entryError;
                if (!entry.is_regular_file(entryError) || entryError) {
                    continue;
                }

                const auto& path = entry.path();
                if (path.extension() == ".json") {
                    names.push_back(path.stem().string());
                }
            }

            std::sort(names.begin(), names.end());
            return names;
        }

        Profile load(const std::string& profileName) const override
        {
            const auto filePath = _path(profileName);
            std::error_code ec;

            Profile profile;
            if (!std::filesystem::exists(filePath, ec)) {
                return profile;
            }

            const auto writeTime = std::filesystem::last_write_time(filePath, ec);
            if (auto it = _cache.find(profileName); it != _cache.end() && it->second.lastWriteTime == writeTime) {
                return it->second.profile;
            }

            if (std::ifstream stream(filePath); stream.is_open()) {
                try {
                    nlohmann::json::parse(stream).get_to(profile);
                } catch (const nlohmann::json::exception& error) {
                    profile = Profile{};
                    if (_errorLogger) {
                        _errorLogger(
                            "JsonProfileRepository: invalid profile '" + profileName + "' at '" +
                            filePath.string() + "': " + error.what());
                    }
                }
            } else {
                if (_errorLogger) {
                    _errorLogger("JsonProfileRepository: failed to open profile '" + filePath.string() + "'");
                }
            }

            return _cache.insert_or_assign(profileName, CachedDocument{ writeTime, std::move(profile) }).first->second.profile;
        }

        ActorProfilePatch loadBaseActorProfile(const std::string& profileName) const override
        {
            return load(profileName).base;
        }

        void saveBaseActorProfile(const std::string& profileName, const ActorProfilePatch& actorProfile) const override
        {
            const auto filePath = _path(profileName);
            std::ifstream input(filePath);
            if (!input.is_open()) {
                throw std::runtime_error("JsonProfileRepository: failed to open profile for saving: " + filePath.string());
            }

            nlohmann::json document = nlohmann::json::parse(input);
            input.close();
            if (!document.is_object()) {
                throw std::runtime_error("JsonProfileRepository: profile document must be a JSON object: " + filePath.string());
            }

            nlohmann::json base = actorProfile;
            _removeNullValues(base);
            _roundFloatValuesToTwoDecimals(base);
            document["base"] = std::move(base);

            std::ofstream output(filePath, std::ios::trunc);
            if (!output.is_open()) {
                throw std::runtime_error("JsonProfileRepository: failed to open profile for writing: " + filePath.string());
            }

            output << document.dump(4) << '\n';
            output.flush();
            if (!output) {
                throw std::runtime_error("JsonProfileRepository: failed to write profile: " + filePath.string());
            }

            _cache.erase(profileName);
        }
    };
}