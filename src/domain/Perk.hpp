#pragma once

#include <algorithm>
#include <vector>

#include "types.hpp"

namespace CompanionsPath
{
    struct Perk
    {
        PerkId perkId;
        PerkTreeId perkTreeId;
        int baseValue = 0;
        int userBaseValue = -1;
        int maxValue = 1;
        int spentPoints = 0;
        int minSkillLevel = 0;
        std::vector<int> minSkillLevels{};
        std::vector<PerkId> parents{};
        std::vector<PerkId> children{};

        int getEffectiveBaseValue() const
        {
            return (userBaseValue >= 0) ? userBaseValue : baseValue;
        }

        int getValue() const
        {
            const int rawValue = getEffectiveBaseValue() + spentPoints;
            if (maxValue == -1) {
                return std::max(0, rawValue);
            }
            return std::clamp(rawValue, 0, maxValue);
        }

        int getRequiredSkillLevelForRank(int rank) const
        {
            if (rank <= 0) {
                return 0;
            }
            if (!minSkillLevels.empty()) {
                const std::size_t idx = std::min<std::size_t>(static_cast<std::size_t>(rank - 1), minSkillLevels.size() - 1);
                return minSkillLevels[idx];
            }
            return minSkillLevel;
        }

        void addPoints(int delta)
        {
            const int maxAddable = (maxValue == -1)
                ? delta
                : std::max(0, maxValue - getValue());
            const int effectiveDelta = std::clamp(delta, -spentPoints, maxAddable);
            spentPoints += effectiveDelta;
        }
    };
}