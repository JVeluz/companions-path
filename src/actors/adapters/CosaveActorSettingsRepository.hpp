#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>

#include <SKSE/SKSE.h>

#include "types.hpp"
#include "domain/ActorSettings.hpp"

#include "../ports/ActorSettingsRepository.hpp"

namespace CompanionsPath
{
    class CosaveActorSettingsRepository final : public ActorSettingsRepository
    {
    public:
        static constexpr std::uint32_t kSerializationUniqueId = 'CPTH';
        static constexpr std::uint32_t kRecordType = 'CPST';
        static constexpr std::uint32_t kSerializationVersion = 1;

    private:
        mutable std::map<ActorId, ActorSettings> _storage;

        CosaveActorSettingsRepository() = default;

        static bool _writeString(SKSE::SerializationInterface* intfc, const std::string& str)
        {
            const auto length = static_cast<std::uint32_t>(str.size());
            if (!intfc->WriteRecordData(&length, sizeof(length))) {
                return false;
            }
            if (length > 0 && !intfc->WriteRecordData(str.data(), length)) {
                return false;
            }
            return true;
        }

        static bool _readString(SKSE::SerializationInterface* intfc, std::string& outStr)
        {
            std::uint32_t length = 0;
            if (!intfc->ReadRecordData(&length, sizeof(length))) {
                return false;
            }
            outStr.resize(length);
            if (length > 0 && !intfc->ReadRecordData(outStr.data(), length)) {
                return false;
            }
            return true;
        }

        void _saveToCosave(SKSE::SerializationInterface* intfc) const
        {
            if (_storage.empty()) {
                return;
            }

            if (!intfc->OpenRecord(kRecordType, kSerializationVersion)) {
                SKSE::log::error("CosaveActorSettingsRepository: failed to open record");
                return;
            }

            const auto actorCount = static_cast<std::uint32_t>(_storage.size());
            intfc->WriteRecordData(&actorCount, sizeof(actorCount));

            for (const auto& [actorId, settings] : _storage) {
                _writeString(intfc, actorId);
                intfc->WriteRecordData(&settings.syncLevelWithPlayer, sizeof(settings.syncLevelWithPlayer));
                intfc->WriteRecordData(&settings.levelMultiplier, sizeof(settings.levelMultiplier));
                intfc->WriteRecordData(&settings.minLevel, sizeof(settings.minLevel));
                intfc->WriteRecordData(&settings.maxLevel, sizeof(settings.maxLevel));
            }
        }

        void _loadRecord(SKSE::SerializationInterface* intfc, std::uint32_t version)
        {
            if (version != kSerializationVersion) {
                SKSE::log::warn("CosaveActorSettingsRepository: unsupported record version {}", version);
                return;
            }

            std::uint32_t actorCount = 0;
            if (!intfc->ReadRecordData(&actorCount, sizeof(actorCount))) {
                return;
            }

            for (std::uint32_t i = 0; i < actorCount; ++i) {
                ActorId actorId;
                if (!_readString(intfc, actorId)) {
                    return;
                }

                ActorSettings settings{};
                if (!intfc->ReadRecordData(&settings.syncLevelWithPlayer, sizeof(settings.syncLevelWithPlayer))) {
                    return;
                }
                if (!intfc->ReadRecordData(&settings.levelMultiplier, sizeof(settings.levelMultiplier))) {
                    return;
                }
                if (!intfc->ReadRecordData(&settings.minLevel, sizeof(settings.minLevel))) {
                    return;
                }
                if (!intfc->ReadRecordData(&settings.maxLevel, sizeof(settings.maxLevel))) {
                    return;
                }

                _storage.insert_or_assign(std::move(actorId), std::move(settings));
            }
        }

        void _revert()
        {
            _storage.clear();
            SKSE::log::info("CosaveActorSettingsRepository: réglages réinitialisés (revert).");
        }

    public:
        CosaveActorSettingsRepository(const CosaveActorSettingsRepository&) = delete;
        CosaveActorSettingsRepository& operator=(const CosaveActorSettingsRepository&) = delete;

        static CosaveActorSettingsRepository& GetSingleton()
        {
            static CosaveActorSettingsRepository instance;
            return instance;
        }

        std::optional<ActorSettings> load(const ActorId& actorId) const override
        {
            if (auto it = _storage.find(actorId); it != _storage.end()) {
                return it->second;
            }
            return std::nullopt;
        }

        void save(ActorId actorId, ActorSettings settings) const override
        {
            if (!settings.syncLevelWithPlayer &&
                settings.levelMultiplier == 1.0f &&
                settings.minLevel == 1 &&
                settings.maxLevel == -1) {
                _storage.erase(actorId);
                return;
            }
            _storage.insert_or_assign(actorId, std::move(settings));
        }

        static void OnSave(SKSE::SerializationInterface* intfc)
        {
            GetSingleton()._saveToCosave(intfc);
        }

        static void BeginLoad()
        {
            GetSingleton()._storage.clear();
        }

        static void LoadRecord(SKSE::SerializationInterface* intfc, std::uint32_t type, std::uint32_t version)
        {
            if (type == kRecordType) {
                GetSingleton()._loadRecord(intfc, version);
            }
        }

        static void EndLoad()
        {
            SKSE::log::info("CosaveActorSettingsRepository: {} acteur(s) chargé(s) depuis la cosave.", GetSingleton()._storage.size());
        }

        static void OnRevert(SKSE::SerializationInterface*)
        {
            GetSingleton()._revert();
        }
    };
}
