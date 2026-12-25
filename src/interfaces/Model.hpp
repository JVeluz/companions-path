#pragma once

#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "domain/Actor.hpp"
#include "skyrim/ports/SkyrimCatalog.hpp"
#include "types.hpp"

namespace CompanionsPath
{
    struct ActorMetadata
    {
        std::string name;
        std::string race;
        std::vector<std::string> tags;
    };

    struct Model
    {
        // Liste ordonnée des compagnons actifs et leurs snapshots métier
        std::vector<ActorId> followerIds;
        std::unordered_map<ActorId, Actor> actors;

        // État de navigation purement UI
        std::optional<ActorId> selectedActorId;
        std::map<std::pair<ActorId, PoolId>, PerkTreeId> selectedPerkTrees;

        // Caches de métadonnées en lecture seule (remplis par Controller)
        std::unordered_map<ActorId, ActorMetadata> actorMetas;
        std::unordered_map<StatId, StatMetadata> statMetas;
        std::unordered_map<PerkId, PerkMetadata> perkMetas;
        std::unordered_map<AbilityId, AbilityMetadata> abilityMetas;

        // Disponibilité des abilities selon les sorts et perks du joueur.
        std::unordered_map<AbilityId, bool> playerAbilityOwnership;
    };
}
