#pragma once

#include <map>

#include "types.hpp"

namespace CompanionsPath
{
    struct ActorContext
    {
        int playerLevel = 1;
        int actorLevel = 1;
        std::map<StatId, float> baseStatValues;
        std::map<PerkId, int> basePerkValues;
    };
}