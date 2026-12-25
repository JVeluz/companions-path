#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <utility>

#include <SKSE/SKSE.h>

#include "types.hpp"
#include "domain/ActorProgress.hpp"

#include "../ports/ActorProgressRepository.hpp"

namespace CompanionsPath
{
    class CosaveProgressRepository final : public ActorProgressRepository
    {
    public:
        static constexpr std::uint32_t kSerializationUniqueId = 'CPTH';
        static constexpr std::uint32_t kRecordType = 'CPPR';
        static constexpr std::uint32_t kSerializationVersion = 2;

    private:
        mutable std::map<ActorId, ActorProgress> _storage;

        CosaveProgressRepository() = default;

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
                SKSE::log::error("CosaveProgressRepository: failed to open record");
                return;
            }

            const auto actorCount = static_cast<std::uint32_t>(_storage.size());
            intfc->WriteRecordData(&actorCount, sizeof(actorCount));

            for (const auto& [actorId, progress] : _storage) {
                _writeString(intfc, actorId);

                const auto abilityCount = static_cast<std::uint32_t>(progress.activeAbilities.size());
                intfc->WriteRecordData(&abilityCount, sizeof(abilityCount));
                for (const auto& abilityId : progress.activeAbilities) {
                    _writeString(intfc, abilityId);
                }

                const auto statCount = static_cast<std::uint32_t>(progress.spentPoints.size());
                intfc->WriteRecordData(&statCount, sizeof(statCount));
                for (const auto& [statId, points] : progress.spentPoints) {
                    _writeString(intfc, statId);
                    const auto serializedPoints = static_cast<std::int32_t>(points);
                    intfc->WriteRecordData(&serializedPoints, sizeof(serializedPoints));
                }

                const auto perkCount = static_cast<std::uint32_t>(progress.spentPerkPoints.size());
                intfc->WriteRecordData(&perkCount, sizeof(perkCount));
                for (const auto& [perkId, points] : progress.spentPerkPoints) {
                    _writeString(intfc, perkId);
                    const auto serializedPoints = static_cast<std::int32_t>(points);
                    intfc->WriteRecordData(&serializedPoints, sizeof(serializedPoints));
                }
            }
        }

        void _loadRecord(SKSE::SerializationInterface* intfc, std::uint32_t version)
        {
            if (version != 1 && version != kSerializationVersion) {
                SKSE::log::warn("CosaveProgressRepository: unsupported record version {}", version);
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

                ActorProgress progress{};

                if (version == 1) {
                    bool hasAbility = false;
                    if (!intfc->ReadRecordData(&hasAbility, sizeof(hasAbility))) {
                        return;
                    }
                    if (hasAbility) {
                        AbilityId abilityId;
                        if (!_readString(intfc, abilityId)) {
                            return;
                        }
                        progress.activeAbilities.insert(std::move(abilityId));
                    }
                } else {
                    std::uint32_t abilityCount = 0;
                    if (!intfc->ReadRecordData(&abilityCount, sizeof(abilityCount))) {
                        return;
                    }
                    for (std::uint32_t a = 0; a < abilityCount; ++a) {
                        AbilityId abilityId;
                        if (!_readString(intfc, abilityId)) {
                            return;
                        }
                        progress.activeAbilities.insert(std::move(abilityId));
                    }
                }

                std::uint32_t statCount = 0;
                if (!intfc->ReadRecordData(&statCount, sizeof(statCount))) {
                    return;
                }

                for (std::uint32_t j = 0; j < statCount; ++j) {
                    StatId statId;
                    std::int32_t points = 0;
                    if (!_readString(intfc, statId) || !intfc->ReadRecordData(&points, sizeof(points))) {
                        return;
                    }
                    if (points > 0) {
                        progress.spentPoints.emplace(std::move(statId), static_cast<int>(points));
                    }
                }

                if (version >= 2) {
                    std::uint32_t perkCount = 0;
                    if (!intfc->ReadRecordData(&perkCount, sizeof(perkCount))) {
                        return;
                    }

                    for (std::uint32_t p = 0; p < perkCount; ++p) {
                        PerkId perkId;
                        std::int32_t points = 0;
                        if (!_readString(intfc, perkId) || !intfc->ReadRecordData(&points, sizeof(points))) {
                            return;
                        }
                        if (points > 0) {
                            progress.spentPerkPoints.emplace(std::move(perkId), static_cast<int>(points));
                        }
                    }
                }

                if (!progress.spentPoints.empty() || !progress.spentPerkPoints.empty() || !progress.activeAbilities.empty()) {
                    _storage.insert_or_assign(std::move(actorId), std::move(progress));
                }
            }
        }

        void _revert()
        {
            _storage.clear();
            SKSE::log::info("CosaveProgressRepository: progression réinitialisée (revert).");
        }

    public:
        CosaveProgressRepository(const CosaveProgressRepository&) = delete;
        CosaveProgressRepository& operator=(const CosaveProgressRepository&) = delete;

        static CosaveProgressRepository& GetSingleton()
        {
            static CosaveProgressRepository instance;
            return instance;
        }

        ActorProgress load(const ActorId& id) const override
        {
            if (auto it = _storage.find(id); it != _storage.end()) {
                return it->second;
            }
            return ActorProgress{};
        }

        void save(const ActorId& id, ActorProgress progress) const override
        {
            if (progress.spentPoints.empty() && progress.spentPerkPoints.empty() && progress.activeAbilities.empty()) {
                _storage.erase(id);
                return;
            }
            _storage.insert_or_assign(id, std::move(progress));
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
            SKSE::log::info("CosaveProgressRepository: {} acteur(s) chargé(s) depuis la cosave.", GetSingleton()._storage.size());
        }

        static void OnRevert(SKSE::SerializationInterface*)
        {
            GetSingleton()._revert();
        }
    };
}