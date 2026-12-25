#pragma once

#include <map>
#include <set>

#include "types.hpp"

namespace CompanionsPath
{
    struct ActorProgress
    {
        std::map<StatId, int> spentPoints;
        std::map<PerkId, int> spentPerkPoints;
        std::set<AbilityId> activeAbilities;
    };
}