#pragma once

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

#include "actors/ActorService.hpp"
#include "actors/ports/SkyrimActor.hpp"
#include "followers/ports/GameFollower.hpp"
#include "interfaces/Action.hpp"
#include "interfaces/Model.hpp"
#include "languages/LanguageService.hpp"
#include "profiles/ProfileService.hpp"
#include "skyrim/ports/SkyrimCatalog.hpp"

namespace CompanionsPath
{
    class Controller
    {
    public:
        struct Dependencies
        {
            LanguageService& languageService;
            ProfileService& profileService;
            ActorService& actorService;
            SkyrimActorInfo& skyrimActorInfo;
            SkyrimActorAbilities& skyrimActorAbilities;
            SkyrimCatalog& skyrimCatalog;
            GameFollower& follower;
        };

        explicit Controller(Dependencies dependencies) : dep(dependencies) {}

        // --- Lecture seule & traductions (utilisés par les vues) ---

        const Model& state() const { return model; }

        std::string text(const std::string& key) const
        {
            std::string val = dep.languageService.get(key);
            return val.empty() ? key : val;
        }

        std::string text(const std::string& key, std::string_view fallback) const
        {
            std::string val = dep.languageService.get(key);
            return (val.empty() || val == key) ? std::string(fallback) : val;
        }

        std::pair<std::string, std::string> resolveLabel(
            const std::string& rawName,
            const std::string& rawDesc,
            const std::string& prefix,
            const std::string& id) const
        {
            std::string name = text(prefix + "." + id + ".name", rawName.empty() ? id : rawName);
            std::string desc = text(prefix + "." + id + ".description", rawDesc);
            return { std::move(name), std::move(desc) };
        }

        std::pair<std::string, std::string> resolveStatLabel(const StatMetadata& metadata) const
        {
            constexpr std::string_view actorValuePrefix = "ActorValue:";
            std::string localizationId = metadata.statId;
            if (localizationId.rfind(actorValuePrefix, 0) == 0) {
                localizationId.erase(0, actorValuePrefix.size());
            }
            return resolveLabel(metadata.displayName, metadata.description, "actorValue", localizationId);
        }

        std::pair<std::string, std::string> resolvePerkLabel(const PerkMetadata& metadata) const
        {
            return resolveLabel(metadata.displayName, metadata.description, "perk", metadata.perkId);
        }

        // --- Chargement & mutations d'état ---

        // À appeler une fois au démarrage (après création du Context)
        void loadCatalog()
        {
            model.statMetas.clear();
            for (StatMetadata& stat : dep.skyrimCatalog.getAllStats()) {
                StatId id = stat.statId;
                model.statMetas.insert_or_assign(std::move(id), std::move(stat));
            }

            model.perkMetas.clear();
            for (PerkMetadata& perk : dep.skyrimCatalog.getAllPerks()) {
                PerkId id = perk.perkId;
                model.perkMetas.insert_or_assign(std::move(id), std::move(perk));
            }
        }

        void reloadAll()
        {
            dep.actorService.invalidateCache();
            refreshFollowers();
        }

        void clearFollowers()
        {
            model.followerIds.clear();
            model.actors.clear();
            model.playerAbilityOwnership.clear();
            model.selectedActorId.reset();
            model.selectedPerkTrees.clear();
        }

        void refreshFollowers()
        {
            model.followerIds.clear();
            model.actors.clear();
            model.playerAbilityOwnership.clear();

            for (const ActorId& actorId : dep.follower.getIds()) {
                model.followerIds.push_back(actorId);
                Actor actor = dep.actorService.getActor(actorId);
                cacheActorMetadata(actorId);
                cacheActorAbilities(actorId, actor);
                model.actors.insert_or_assign(actorId, std::move(actor));
            }

            ensureValidSelection();
        }

        void selectFollower(const ActorId& actorId)
        {
            if (std::find(model.followerIds.begin(), model.followerIds.end(), actorId) == model.followerIds.end()) {
                return;
            }
            model.selectedActorId = actorId;
        }

        void selectPerkTree(const ActorId& actorId, const PoolId& poolId, const PerkTreeId& treeId)
        {
            model.selectedPerkTrees[std::make_pair(actorId, poolId)] = treeId;
        }

        void modifyStatPoints(const ActorId& actorId, const StatId& statId, int delta)
        {
            updateActorSnapshot(actorId, dep.actorService.addStatPoints(actorId, statId, delta));
        }

        void respecStatPool(const ActorId& actorId, const PoolId& poolId)
        {
            updateActorSnapshot(actorId, dep.actorService.respecStatPool(actorId, poolId));
        }

        void modifyPerkPoints(const ActorId& actorId, const PerkId& perkId, int delta)
        {
            updateActorSnapshot(actorId, dep.actorService.addPerkPoints(actorId, perkId, delta));
        }

        void respecPerkPool(const ActorId& actorId, const PoolId& poolId)
        {
            updateActorSnapshot(actorId, dep.actorService.respecPerkPool(actorId, poolId));
        }

        void toggleAbility(const ActorId& actorId, const AbilityGroupId& groupId, const AbilityId& abilityId)
        {
            if (dep.actorService.toggleAbility(actorId, groupId, abilityId)) {
                updateActorSnapshot(actorId, dep.actorService.getActor(actorId));
            }
        }

        void clearAbilityGroup(const ActorId& actorId, const AbilityGroupId& groupId)
        {
            dep.actorService.clearAbilityGroup(actorId, groupId);
            updateActorSnapshot(actorId, dep.actorService.getActor(actorId));
        }

        void saveActorSettings(const ActorId& actorId, const ActorSettings& settings)
        {
            dep.actorService.saveSettings(actorId, settings);
            updateActorSnapshot(actorId, dep.actorService.getActor(actorId));
        }

        const std::string& profileName() const
        {
            return dep.profileService.profileName();
        }

        ActorProfilePatch loadBaseActorProfile(const std::string& profileName) const
        {
            return dep.profileService.loadBaseActorProfile(profileName);
        }

        void setProfileName(const std::string& profileName)
        {
            if (profileName.empty() || profileName == dep.profileService.profileName()) {
                return;
            }

            dep.profileService.setProfileName(profileName);
            reloadAll();
        }

        void saveBaseActorProfile(const std::string& profileName, const ActorProfilePatch& actorProfile)
        {
            dep.profileService.saveBaseActorProfile(profileName, actorProfile);
            if (profileName == dep.profileService.profileName()) {
                reloadAll();
            }
        }

        void clearNavigationState()
        {
            model.selectedActorId.reset();
            model.selectedPerkTrees.clear();
        }

        // Exécute l'action éventuelle déclenchée pendant la frame, après le rendu
        void apply(const PendingAction& action)
        {
            switch (action.type) {
            case PendingAction::Type::None:
                break;
            case PendingAction::Type::RefreshAll:
                reloadAll();
                break;
            case PendingAction::Type::SelectFollower:
                selectFollower(action.actorId);
                break;
            case PendingAction::Type::ModifyStatPoints:
                modifyStatPoints(action.actorId, action.statId, action.delta);
                break;
            case PendingAction::Type::RespecStatPool:
                respecStatPool(action.actorId, action.poolId);
                break;
            case PendingAction::Type::ModifyPerkPoints:
                modifyPerkPoints(action.actorId, action.perkId, action.delta);
                break;
            case PendingAction::Type::RespecPerkPool:
                respecPerkPool(action.actorId, action.poolId);
                break;
            case PendingAction::Type::SelectPerkTree:
                selectPerkTree(action.actorId, action.poolId, action.treeId);
                break;
            case PendingAction::Type::ToggleAbility:
                toggleAbility(action.actorId, action.groupId, action.abilityId);
                break;
            case PendingAction::Type::ClearAbilityGroup:
                clearAbilityGroup(action.actorId, action.groupId);
                break;
            case PendingAction::Type::SaveActorSettings:
                saveActorSettings(action.actorId, action.actorSettings);
                break;
            case PendingAction::Type::SetProfileName:
                setProfileName(action.profileName);
                break;
            case PendingAction::Type::SaveBaseActorProfile:
                saveBaseActorProfile(action.profileName, action.baseActorProfile);
                break;
            }
        }

    private:
        Dependencies dep;
        Model model;

        void ensureValidSelection()
        {
            if (model.followerIds.empty()) {
                model.selectedActorId.reset();
                return;
            }

            if (!model.selectedActorId.has_value() ||
                std::find(model.followerIds.begin(), model.followerIds.end(), *model.selectedActorId) == model.followerIds.end()) {
                model.selectedActorId = model.followerIds.front();
            }
        }

        void cacheActorMetadata(const ActorId& actorId)
        {
            if (model.actorMetas.contains(actorId)) {
                return;
            }

            ActorMetadata meta;
            meta.name = dep.skyrimActorInfo.getName(actorId);
            meta.race = dep.skyrimActorInfo.getRace(actorId);
            meta.tags = dep.skyrimActorInfo.getTags(actorId);
            model.actorMetas.insert_or_assign(actorId, std::move(meta));
        }

        void cacheActorAbilities(const ActorId& actorId, const Actor& actor)
        {
            for (const auto& [groupId, group] : actor.abilityGroups) {
                (void)groupId;
                for (const AbilityId& abilityId : group.items) {
                    if (!model.abilityMetas.contains(abilityId)) {
                        model.abilityMetas.insert_or_assign(abilityId, dep.skyrimCatalog.getAbility(abilityId));
                    }
                    model.playerAbilityOwnership[abilityId] =
                        dep.skyrimActorAbilities.hasAbility("player", abilityId);
                }
            }
        }

        void updateActorSnapshot(const ActorId& actorId, Actor actor)
        {
            cacheActorAbilities(actorId, actor);
            model.actors.insert_or_assign(actorId, std::move(actor));
        }
    };
}
