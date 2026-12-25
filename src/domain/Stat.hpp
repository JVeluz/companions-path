#pragma once

#include <algorithm>
#include <cmath>

#include "types.hpp"

namespace CompanionsPath
{
    struct Stat
    {
        StatId statId;
        PoolId poolId;
        float baseValue = 0.0f;
        float userBaseValue = -1.0f;
        int spentPoints = 0;
        float valuePerPoint = 1.0f;
        float maxValue = -1.0f;

        float getEffectiveBaseValue() const
        {
            return (userBaseValue >= 0.0f) ? userBaseValue : baseValue;
        }

        float getValue() const
        {
            return getEffectiveBaseValue() + (valuePerPoint * static_cast<float>(spentPoints));
        }

        void addPoints(int delta)
        {
            int maxAddable = delta;

            if (delta > 0 && maxValue >= 0.0f && valuePerPoint > 0.0f) {
                const float remainingBeforeCap = std::max(0.0f, maxValue - getValue());
                const int maxPointsBeforeCap = static_cast<int>(std::floor(remainingBeforeCap / valuePerPoint));
                maxAddable = std::min(delta, maxPointsBeforeCap);
            }

            const int clampedDelta = std::max(-spentPoints, maxAddable);
            spentPoints += clampedDelta;
        }
    };
}