#pragma once

#include <set>
#include <utility>

#include "types.hpp"
#include "Actor.hpp"
#include "ActorContext.hpp"
#include "ActorProfile.hpp"
#include "ActorProgress.hpp"
#include "domain/ActorSettings.hpp"

namespace CompanionsPath
{
    class ActorFactory
    {
    public:
        static Actor create(
            ActorId actorId,
            const ActorProfile& profile,
            const ActorProgress& progress = {},
            const ActorContext& context = {})
        {
            Actor actor{
                .actorId = std::move(actorId),
                .levelMultiplier = profile.levelMultiplier,
                .syncLevelWithPlayer = profile.syncLevelWithPlayer,
                .minLevel = profile.minLevel,
                .maxLevel = profile.maxLevel
            };

            std::set<AbilityId> allEligible;
            for (const auto& [groupId, profileGroup] : profile.abilities) {
                actor.abilityGroups.emplace(groupId, AbilityGroup{
                    .maxActive = profileGroup.maxActive,
                    .items = profileGroup.items
                });
                allEligible.insert(profileGroup.items.begin(), profileGroup.items.end());
            }

            for (const auto& abilityId : progress.activeAbilities) {
                if (allEligible.contains(abilityId)) {
                    actor.activeAbilities.insert(abilityId);
                }
            }

            for (const auto& [poolId, statGroup] : profile.stats) {
                actor.statPools.emplace(poolId, Pool{
                    .poolId = poolId,
                    .pointsPerLevel = statGroup.pointsPerLevel
                });

                for (const auto& [statId, item] : statGroup.items) {
                    actor.stats.emplace(statId, Stat{
                        .statId = statId,
                        .poolId = poolId,
                        .userBaseValue = profile.baseValues.contains(statId) ? profile.baseValues.at(statId) : -1,
                        .spentPoints = progress.spentPoints.contains(statId) ? progress.spentPoints.at(statId) : 0,
                        .valuePerPoint = item.valuePerPoint,
                        .maxValue = item.maxValue
                    });
                }
            }

            for (const auto& [poolId, perkGroup] : profile.perks) {
                actor.perkPools.emplace(poolId, Pool{
                    .poolId = poolId,
                    .pointsPerLevel = perkGroup.pointsPerLevel
                });

                for (const auto& [treeId, profileTree] : perkGroup.items) {
                    actor.perkTrees.emplace(treeId, PerkTree{
                        .perkTreeId = treeId,
                        .poolId = poolId,
                        .associatedSkill = profileTree.associatedSkill
                    });

                    for (const auto& [perkId, profilePerk] : profileTree.perks) {
                        actor.perks.emplace(perkId, Perk{
                            .perkId = perkId,
                            .perkTreeId = treeId,
                            .userBaseValue = profile.basePerkValues.contains(perkId) ? profile.basePerkValues.at(perkId) : -1,
                            .maxValue = profilePerk.maxValue,
                            .spentPoints = progress.spentPerkPoints.contains(perkId) ? progress.spentPerkPoints.at(perkId) : 0,
                            .minSkillLevel = profilePerk.minSkillLevel,
                            .minSkillLevels = profilePerk.minSkillLevels,
                            .parents = profilePerk.parents,
                            .children = profilePerk.children
                        });
                    }
                }
            }

            applyContext(actor, context);
            return actor;
        }

        static void applyContext(Actor& actor, const ActorContext& context)
        {
            actor.actorLevel = context.actorLevel;
            actor.playerLevel = context.playerLevel;

            for (auto& [statId, stat] : actor.stats) {
                if (context.baseStatValues.contains(statId)) {
                    stat.baseValue = context.baseStatValues.at(statId);
                }
            }

            for (auto& [perkId, perk] : actor.perks) {
                if (context.basePerkValues.contains(perkId)) {
                    perk.baseValue = context.basePerkValues.at(perkId);
                }
            }
        }

        static ActorProgress exportProgress(const Actor& actor)
        {
            ActorProgress progress{ .activeAbilities = actor.activeAbilities };

            for (const auto& [statId, stat] : actor.stats) {
                if (stat.spentPoints > 0) {
                    progress.spentPoints[statId] = stat.spentPoints;
                }
            }

            for (const auto& [perkId, perk] : actor.perks) {
                if (perk.spentPoints > 0) {
                    progress.spentPerkPoints[perkId] = perk.spentPoints;
                }
            }

            return progress;
        }

        static void applySettings(Actor& actor, const ActorSettings& settings)
        {
            actor.syncLevelWithPlayer = settings.syncLevelWithPlayer;
            actor.levelMultiplier = settings.levelMultiplier;
            actor.maxLevel = settings.maxLevel;
            actor.minLevel = settings.minLevel;
        }

        static ActorSettings exportSettings(const Actor& actor)
        {
            ActorSettings settings;

            settings.syncLevelWithPlayer = actor.syncLevelWithPlayer;
            settings.levelMultiplier = actor.levelMultiplier;
            settings.maxLevel = actor.maxLevel;
            settings.minLevel = actor.minLevel;

            return settings;
        }
    };
}