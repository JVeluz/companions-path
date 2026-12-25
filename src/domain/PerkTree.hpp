#pragma once

#include "types.hpp"

namespace CompanionsPath
{
    struct PerkTree
    {
        PerkTreeId perkTreeId;
        PoolId poolId;
        StatId associatedSkill;
    };
}