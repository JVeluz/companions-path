#pragma once

#include "domain/Profile.hpp"
#include <string>
#include <vector>

namespace CompanionsPath
{
    class ProfileRepository
    {
    public:
        virtual ~ProfileRepository() = default;
        virtual std::vector<std::string> getProfilesName() const = 0;
        virtual Profile load(const std::string& profileName) const = 0;
        virtual ActorProfilePatch loadBaseActorProfile(const std::string& profileName) const = 0;
        virtual void saveBaseActorProfile(const std::string& profileName, const ActorProfilePatch& actorProfile) const = 0;
    };
}