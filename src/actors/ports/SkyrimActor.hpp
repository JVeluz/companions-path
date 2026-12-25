#pragma once

#include <map>
#include <string>
#include <vector>

#include "types.hpp"

namespace CompanionsPath
{
    class SkyrimActorInfo
    {
    public:
        virtual ~SkyrimActorInfo() = default;

        virtual std::string getName(const ActorId& actorId) const = 0;
        virtual std::string getRace(const ActorId& actorId) const = 0;
        virtual std::vector<std::string> getTags(const ActorId& actorId) const = 0;
        virtual int getLevel(const ActorId& actorId) const = 0;
    };

    class SkyrimActorStats
    {
    public:
        virtual ~SkyrimActorStats() = default;

        virtual float getBaseValue(const ActorId& actorId, StatId statId) const = 0;
        virtual std::map<StatId, float> getBaseValues(const ActorId& actorId) const = 0;
        virtual void setBaseValue(const ActorId& actorId, StatId statId, float value) = 0;
    };

    class SkyrimActorPerks
    {
    public:
        virtual ~SkyrimActorPerks() = default;

        virtual bool hasPerk(const ActorId& actorId, const PerkId& perkId) const = 0;
        virtual int getPerkRank(const ActorId& actorId, const PerkId& perkId) const = 0;
        virtual void setPerkRank(const ActorId& actorId, const PerkId& perkId, int rank) = 0;
        virtual std::map<PerkId, int> getBasePerkValues(const ActorId& actorId) const = 0;
        virtual void addPerk(const ActorId& actorId, const PerkId& perkId) = 0;
        virtual void removePerk(const ActorId& actorId, const PerkId& perkId) = 0;
    };

    class SkyrimActorAbilities
    {
    public:
        virtual ~SkyrimActorAbilities() = default;

        virtual bool hasAbility(const ActorId& actorId, const AbilityId& abilityId) = 0;
        virtual void addAbility(const ActorId& actorId, const AbilityId& abilityId) = 0;
        virtual void removeAbility(const ActorId& actorId, const AbilityId& abilityId) = 0;
    };
}