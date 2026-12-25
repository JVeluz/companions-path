#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <vector>

#include "AbilityGroup.hpp"
#include "Perk.hpp"
#include "PerkTree.hpp"
#include "Pool.hpp"
#include "Stat.hpp"
#include "types.hpp"

namespace CompanionsPath
{
    struct Actor
    {
        ActorId actorId;
        int actorLevel = 1;
        int playerLevel = 1;

        float levelMultiplier = 1.f;
        bool syncLevelWithPlayer = false;
        int minLevel = 1;
        int maxLevel = -1;

        std::map<AbilityGroupId, AbilityGroup> abilityGroups;
        std::set<AbilityId> activeAbilities;

        std::map<PoolId, Pool> statPools;
        std::map<StatId, Stat> stats;

        std::map<PoolId, Pool> perkPools;
        std::map<PerkId, Perk> perks;
        std::map<PerkTreeId, PerkTree> perkTrees;

        int getVirtualLevel() const
        {
            const int baseLevel = syncLevelWithPlayer ? playerLevel : actorLevel;
            const int calculatedLevel = static_cast<int>(baseLevel * levelMultiplier);

            if (maxLevel > 0) {
                return std::clamp(calculatedLevel, minLevel, maxLevel);
            }
            return std::max(minLevel, calculatedLevel);
        }

        int getRemainingStatPoolPoints(const PoolId& poolId) const
        {
            const auto poolIt = statPools.find(poolId);
            if (poolIt == statPools.end()) {
                return 0;
            }

            int spent = 0;
            for (const auto& [_, stat] : stats) {
                if (stat.poolId == poolId) {
                    spent += stat.spentPoints;
                }
            }

            return poolIt->second.getPoints(getVirtualLevel()) - spent;
        }

        int getRemainingPerkPoolPoints(const PoolId& poolId) const
        {
            const auto poolIt = perkPools.find(poolId);
            if (poolIt == perkPools.end()) {
                return 0;
            }

            int spent = 0;
            for (const auto& [_, perk] : perks) {
                if (perkTrees.contains(perk.perkTreeId) && perkTrees.at(perk.perkTreeId).poolId == poolId) {
                    spent += perk.spentPoints;
                }
            }

            return poolIt->second.getPoints(getVirtualLevel()) - spent;
        }

        int getRequiredSkillLevelForActivePerks(const StatId& skillId) const
        {
            int maxRequired = 0;
            for (const auto& [_, perk] : perks) {
                if (perk.spentPoints > 0 && perkTrees.contains(perk.perkTreeId)) {
                    if (perkTrees.at(perk.perkTreeId).associatedSkill == skillId) {
                        maxRequired = std::max(maxRequired, perk.getRequiredSkillLevelForRank(perk.getValue()));
                    }
                }
            }
            return maxRequired;
        }

        bool addStatPoints(const StatId& statId, int delta)
        {
            if (!stats.contains(statId)) {
                return false;
            }

            Stat& stat = stats.at(statId);
            int effectiveDelta = delta;

            if (delta < 0) {
                const int minRequiredSkill = getRequiredSkillLevelForActivePerks(statId);
                if (minRequiredSkill > 0 && stat.valuePerPoint > 0.0f) {
                    const float maxRemovableValue = std::max(0.0f, stat.getValue() - static_cast<float>(minRequiredSkill));
                    const int maxRemovablePoints = static_cast<int>(std::floor(maxRemovableValue / stat.valuePerPoint));
                    effectiveDelta = -std::min(-delta, maxRemovablePoints);
                }
            } else if (delta > 0) {
                const int remaining = std::max(0, getRemainingStatPoolPoints(stat.poolId));
                effectiveDelta = std::min(delta, remaining);
            }

            if (effectiveDelta == 0) {
                return false;
            }

            const int before = stat.spentPoints;
            stat.addPoints(effectiveDelta);
            return stat.spentPoints != before;
        }

        bool canAddPerkPoints(const PerkId& perkId, int delta) const
        {
            if (!perks.contains(perkId)) {
                return false;
            }

            const Perk& perk = perks.at(perkId);
            if (!perkTrees.contains(perk.perkTreeId)) {
                return false;
            }

            const PerkTree& tree = perkTrees.at(perk.perkTreeId);

            if (delta > 0) {
                float currentSkillValue = 0.0f;
                if (!tree.associatedSkill.empty() && stats.contains(tree.associatedSkill)) {
                    currentSkillValue = stats.at(tree.associatedSkill).getValue();
                }

                const int nextRank = perk.getValue() + 1;
                if (currentSkillValue < static_cast<float>(perk.getRequiredSkillLevelForRank(nextRank))) {
                    return false;
                }

                if (!perk.parents.empty()) {
                    const bool hasUnlockedParent = std::ranges::any_of(perk.parents, [&](const PerkId& parentId) {
                        return perks.contains(parentId) && perks.at(parentId).getValue() >= 1;
                    });
                    if (!hasUnlockedParent) {
                        return false;
                    }
                }
            } else if (delta < 0) {
                const int nextValue = perk.getValue() + delta;
                if (nextValue < 1) {
                    const bool hasActiveChild = std::ranges::any_of(perk.children, [&](const PerkId& childId) {
                        return perks.contains(childId) && perks.at(childId).spentPoints > 0;
                    });
                    if (hasActiveChild) {
                        return false;
                    }
                }
            }

            return true;
        }

        bool addPerkPoints(const PerkId& perkId, int delta)
        {
            if (!canAddPerkPoints(perkId, delta)) {
                return false;
            }

            Perk& perk = perks.at(perkId);
            const PoolId& poolId = perkTrees.at(perk.perkTreeId).poolId;

            int boundedDelta = delta;
            if (delta > 0) {
                const int remaining = std::max(0, getRemainingPerkPoolPoints(poolId));
                boundedDelta = std::min(delta, remaining);
            }

            if (boundedDelta == 0) {
                return false;
            }

            const int before = perk.spentPoints;
            perk.addPoints(boundedDelta);
            return perk.spentPoints != before;
        }

        void respec()
        {
            for (auto& [_, stat] : stats) {
                stat.spentPoints = 0;
            }
            for (auto& [_, perk] : perks) {
                perk.spentPoints = 0;
            }
        }

        void respecStatPool(const PoolId& poolId)
        {
            for (auto& [_, stat] : stats) {
                if (stat.poolId == poolId) {
                    stat.spentPoints = 0;
                }
            }
        }

        void respecPerkPool(const PoolId& poolId)
        {
            for (auto& [_, perk] : perks) {
                if (perkTrees.contains(perk.perkTreeId) && perkTrees.at(perk.perkTreeId).poolId == poolId) {
                    perk.spentPoints = 0;
                }
            }
        }

        int getActiveAbilityCount(const AbilityGroupId& groupId) const
        {
            const auto groupIt = abilityGroups.find(groupId);
            if (groupIt == abilityGroups.end()) {
                return 0;
            }

            int count = 0;
            for (const auto& id : groupIt->second.items) {
                if (activeAbilities.contains(id)) {
                    ++count;
                }
            }
            return count;
        }

        bool canActivateAbility(const AbilityGroupId& groupId, const AbilityId& abilityId) const
        {
            const auto groupIt = abilityGroups.find(groupId);
            if (groupIt == abilityGroups.end()) {
                return false;
            }

            const auto& group = groupIt->second;
            if (std::ranges::find(group.items, abilityId) == group.items.end()) {
                return false;
            }

            if (activeAbilities.contains(abilityId)) {
                return true;
            }

            if (group.maxActive == 0) {
                return false;
            }

            if (group.maxActive == 1 || group.maxActive < 0) {
                return true;
            }

            return getActiveAbilityCount(groupId) < group.maxActive;
        }

        bool toggleAbility(const AbilityGroupId& groupId, const AbilityId& abilityId)
        {
            const auto groupIt = abilityGroups.find(groupId);
            if (groupIt == abilityGroups.end()) {
                return false;
            }

            const auto& group = groupIt->second;
            if (std::ranges::find(group.items, abilityId) == group.items.end()) {
                return false;
            }

            if (activeAbilities.contains(abilityId)) {
                activeAbilities.erase(abilityId);
                return true;
            }

            if (group.maxActive == 0) {
                return false;
            }

            if (group.maxActive == 1) {
                for (const auto& itemId : group.items) {
                    activeAbilities.erase(itemId);
                }
                activeAbilities.insert(abilityId);
                return true;
            }

            if (group.maxActive > 1 && getActiveAbilityCount(groupId) >= group.maxActive) {
                return false;
            }

            activeAbilities.insert(abilityId);
            return true;
        }

        bool clearAbilityGroup(const AbilityGroupId& groupId)
        {
            const auto groupIt = abilityGroups.find(groupId);
            if (groupIt == abilityGroups.end()) {
                return false;
            }

            bool modified = false;
            for (const auto& itemId : groupIt->second.items) {
                if (activeAbilities.erase(itemId) > 0) {
                    modified = true;
                }
            }
            return modified;
        }
    };
}