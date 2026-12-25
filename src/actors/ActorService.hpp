#pragma once

#include <set>

#include "domain/ActorSettings.hpp"
#include "types.hpp"
#include "domain/Actor.hpp"
#include "domain/ActorContext.hpp"
#include "domain/ActorFactory.hpp"
#include "domain/ActorProfile.hpp"
#include "domain/ActorProgress.hpp"

#include "profiles/ProfileService.hpp"

#include "actors/ActorCache.hpp"
#include "actors/ports/SkyrimActor.hpp"
#include "actors/ports/ActorSettingsRepository.hpp"
#include "actors/ports/ActorProgressRepository.hpp"

namespace CompanionsPath
{
    class ActorService
    {
    public:
        struct Dependencies
        {
            ActorCache& actorCache;
            SkyrimActorInfo& skyrimActorInfo;
            SkyrimActorStats& skyrimActorStats;
            SkyrimActorPerks& skyrimActorPerks;
            SkyrimActorAbilities& skyrimActorAbilities;
            ActorProgressRepository& actorProgressRepository;
            ActorSettingsRepository& actorSettingsRepository;
            ProfileService& profileService;
        };

    private:
        Dependencies _dependencies;

        Actor& _getMutableActor(const ActorId& actorId) const
        {
            const ActorContext context = ActorContext{
                .playerLevel = _dependencies.skyrimActorInfo.getLevel("player"),
                .actorLevel = _dependencies.skyrimActorInfo.getLevel(actorId),
                .baseStatValues = _dependencies.skyrimActorStats.getBaseValues(actorId),
                .basePerkValues = _dependencies.skyrimActorPerks.getBasePerkValues(actorId)
            };

            if (_dependencies.actorCache.contains(actorId)) {
                return _dependencies.actorCache.get(actorId, context);
            }

            const ActorProfile profile = _dependencies.profileService.getActorProfile({
                .actorId = actorId,
                .race = _dependencies.skyrimActorInfo.getRace(actorId),
                .tags = _dependencies.skyrimActorInfo.getTags(actorId)
            });

            const ActorProgress progress = _dependencies.actorProgressRepository.load(actorId);

            Actor& actor = _dependencies.actorCache.create(actorId, context, profile, progress);
            if (const auto settings = _dependencies.actorSettingsRepository.load(actorId)) {
                ActorFactory::applySettings(actor, *settings);
            }
            return actor;
        }

        void _saveProgress(const Actor& actor) const
        {
            const ActorProgress progress = ActorFactory::exportProgress(actor);
            _dependencies.actorProgressRepository.save(actor.actorId, progress);
        }

        void _syncStats(const Actor& actor) const
        {
            for (const auto& [statId, stat] : actor.stats) {
                _dependencies.skyrimActorStats.setBaseValue(actor.actorId, statId, stat.getValue());
            }
        }

        void _syncPerks(const Actor& actor) const
        {
            for (const auto& [perkId, perk] : actor.perks) {
                _dependencies.skyrimActorPerks.setPerkRank(actor.actorId, perkId, perk.getValue());
            }
        }

        void _syncAbilities(const ActorId& actorId, const std::set<AbilityId>& before, const std::set<AbilityId>& after) const
        {
            for (const auto& id : before) {
                if (!after.contains(id)) {
                    _dependencies.skyrimActorAbilities.removeAbility(actorId, id);
                }
            }
            for (const auto& id : after) {
                if (!before.contains(id)) {
                    _dependencies.skyrimActorAbilities.addAbility(actorId, id);
                }
            }
        }

    public:
        explicit ActorService(Dependencies deps) noexcept : _dependencies(deps) {}

        void invalidateCache() const
        {
            _dependencies.actorCache.invalidate();
        }

        const Actor& getActor(const ActorId& actorId) const
        {
            return _getMutableActor(actorId);
        }

        void saveSettings(const ActorId& actorId, const ActorSettings& settings) const
        {
            _dependencies.actorSettingsRepository.save(actorId, settings);
            _dependencies.actorCache.invalidate(actorId);
        }

        const Actor& addStatPoints(const ActorId& actorId, const StatId& statId, int amount = 1)
        {
            Actor& actor = _getMutableActor(actorId);
            if (actor.addStatPoints(statId, amount)) {
                _saveProgress(actor);
                _syncStats(actor);
            }
            return actor;
        }

        const Actor& addPerkPoints(const ActorId& actorId, const PerkId& perkId, int amount = 1)
        {
            Actor& actor = _getMutableActor(actorId);
            if (actor.addPerkPoints(perkId, amount)) {
                _saveProgress(actor);
                _syncPerks(actor);
            }
            return actor;
        }

        const Actor& respec(const ActorId& actorId)
        {
            Actor& actor = _getMutableActor(actorId);
            actor.respec();
            _saveProgress(actor);
            _syncStats(actor);
            _syncPerks(actor);
            return actor;
        }

        const Actor& respecStatPool(const ActorId& actorId, const PoolId& poolId)
        {
            Actor& actor = _getMutableActor(actorId);
            actor.respecStatPool(poolId);
            _saveProgress(actor);
            _syncStats(actor);
            return actor;
        }

        const Actor& respecPerkPool(const ActorId& actorId, const PoolId& poolId)
        {
            Actor& actor = _getMutableActor(actorId);
            actor.respecPerkPool(poolId);
            _saveProgress(actor);
            _syncPerks(actor);
            return actor;
        }

        bool toggleAbility(const ActorId& actorId, const AbilityGroupId& groupId, const AbilityId& abilityId)
        {
            Actor& actor = _getMutableActor(actorId);
            const auto previous = actor.activeAbilities;

            if (!actor.toggleAbility(groupId, abilityId)) {
                return false;
            }

            _saveProgress(actor);
            _syncAbilities(actorId, previous, actor.activeAbilities);
            return true;
        }

        void clearAbilityGroup(const ActorId& actorId, const AbilityGroupId& groupId)
        {
            Actor& actor = _getMutableActor(actorId);
            const auto previous = actor.activeAbilities;

            if (actor.clearAbilityGroup(groupId)) {
                _saveProgress(actor);
                _syncAbilities(actorId, previous, actor.activeAbilities);
            }
        }
    };
}