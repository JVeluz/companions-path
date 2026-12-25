#pragma once

#include <algorithm>

#include "types.hpp"

namespace CompanionsPath
{
    struct Pool
    {
        PoolId poolId;
        float pointsPerLevel = 1.f;

        int getPoints(int level) const
        {
            if (pointsPerLevel <= 0.0f) {
                return 0;
            }
            return static_cast<int>((std::max(level, 0) - 1) * pointsPerLevel);
        }
    };
}