#pragma once

#include <string>
#include <utility>

#include "domain/ActorProfile.hpp"
#include "domain/Config.hpp"

#include "configuration/ConfigService.hpp"
#include "profiles/ports/ProfileRepository.hpp"
#include "skyrim/ports/SkyrimCatalog.hpp"

namespace CompanionsPath
{
    class ProfileService
    {
    public:
        struct Dependencies
        {
            Config& config;
            ConfigService& configService;
            ProfileRepository& profileRepository;
            SkyrimCatalog& skyrimCatalog;
        };

    private:
        Dependencies _dependencies;

    public:
        explicit ProfileService(Dependencies deps) noexcept : _dependencies(deps) {}

        const std::string& profileName() const noexcept
        {
            return _dependencies.config.profileName;
        }

        void setProfileName(std::string profileName)
        {
            _dependencies.config.profileName = std::move(profileName);
            _dependencies.configService.save(_dependencies.config);
        }

        ActorProfilePatch loadBaseActorProfile(const std::string& profileName) const
        {
            return _dependencies.profileRepository.loadBaseActorProfile(profileName);
        }

        void saveBaseActorProfile(const std::string& profileName, const ActorProfilePatch& actorProfile) const
        {
            _dependencies.profileRepository.saveBaseActorProfile(profileName, actorProfile);
        }

        ActorProfile getActorProfile(const ActorProfileQuery& query) const
        {
            Profile profile = _dependencies.profileRepository.load(_dependencies.config.profileName);
            ActorProfile actorProfile = profile.resolve(query);
            actorProfile.fillDefaultPerkTrees(_dependencies.skyrimCatalog.getPerkTrees());
            return actorProfile;
        }
    };
}
