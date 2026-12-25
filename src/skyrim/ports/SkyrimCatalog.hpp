#pragma once

#include <map>
#include <string>
#include <vector>

#include "types.hpp"
#include "domain/ActorProfile.hpp"

namespace CompanionsPath
{
    struct StatMetadata
    {
        StatId statId;
        std::string displayName;
        std::string description;
    };

    struct PerkMetadata
    {
        PerkId perkId;
        std::string displayName;
        std::string description;
        float horizontalPosition = 0.0f;
        float verticalPosition = 0.0f;
    };

    struct AbilityMetadata
    {
        AbilityId abilityId;
        std::string displayName;
        std::string description;
    };

    class SkyrimCatalog
    {
    public:
        virtual ~SkyrimCatalog() = default;
        virtual std::vector<StatMetadata> getAllStats() const = 0;
        virtual std::vector<PerkMetadata> getAllPerks() const = 0;
        virtual AbilityMetadata getAbility(const AbilityId& abilityId) const = 0;
        virtual std::map<PerkTreeId, ActorProfile::PerkTree> getPerkTrees() const = 0;
    };
}