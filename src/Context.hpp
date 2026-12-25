#pragma once

#include <memory>

#include "domain/Config.hpp"
#include "configuration/ConfigService.hpp"
#include "configuration/adapters/JsonConfigRepository.hpp"

#include "actors/ActorCache.hpp"
#include "actors/ActorService.hpp"
#include "actors/adapters/SkseActorAbilities.hpp"
#include "actors/adapters/SkseActorInfo.hpp"
#include "actors/adapters/SkseActorPerks.hpp"
#include "actors/adapters/SkseActorStats.hpp"
#include "actors/adapters/CosaveProgressRepository.hpp"
#include "actors/adapters/CosaveActorSettingsRepository.hpp"

#include "interfaces/Controller.hpp"
#include "profiles/adapters/JsonProfileRepository.hpp"
#include "profiles/ProfileService.hpp"

#include "followers/adapters/SkyrimFollower.hpp"

#include "languages/LanguageService.hpp"
#include "languages/adapters/JsonLanguageRepository.hpp"

#include "skyrim/adapters/SkseSkyrimCatalog.hpp"

#include "interfaces/Controller.hpp"

namespace CompanionsPath
{
    struct Context
    {
        Config config{};
        JsonConfigRepository configRepository{};
        ConfigService configService{{
            config,
            configRepository
        }};

        // Cache - Actors
        ActorCache actorCache{};

        // Adapters - Actors
        SkseActorInfo skyrimActorInfo{};
        SkseActorStats skyrimActorStats{};
        SkseActorPerks skyrimActorPerks{};
        SkseActorAbilities skyrimActorAbilities{};
        SkseSkyrimCatalog skyrimCatalog{};
        CosaveProgressRepository& actorProgressRepository{
            CosaveProgressRepository::GetSingleton()
        };
        CosaveActorSettingsRepository& actorSettingsRepository{
            CosaveActorSettingsRepository::GetSingleton()
        };

        // Adapters & Services - Profiles
        JsonProfileRepository actorProfileRepository{};
        ProfileService profileService{{
            config,
            configService,
            actorProfileRepository,
            skyrimCatalog
        }};

        // Services - Actors
        ActorService actorService{{
            actorCache,
            skyrimActorInfo,
            skyrimActorStats,
            skyrimActorPerks,
            skyrimActorAbilities,
            actorProgressRepository,
            actorSettingsRepository,
            profileService
        }};

        // Adapters & Services - Followers
        SkyrimFollower skyrimFollower{};

        // Adapters & Services - Languages
        JsonLanguageRepository languageRepository{};
        LanguageService languageService{{
            config,
            languageRepository
        }};

        // Presentation
        Controller controller{{
            languageService,
            profileService,
            actorService,
            skyrimActorInfo,
            skyrimActorAbilities,
            skyrimCatalog,
            skyrimFollower
        }};
    };

    inline std::unique_ptr<Context> g_context = nullptr;
}