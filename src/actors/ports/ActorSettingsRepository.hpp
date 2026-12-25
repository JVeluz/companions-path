#pragma once

#include <optional>

#include "types.hpp"

#include "domain/ActorSettings.hpp"

namespace CompanionsPath
{
    class ActorSettingsRepository
    {
    public:
        virtual ~ActorSettingsRepository() = default;
        virtual std::optional<ActorSettings> load(const ActorId& actorId) const = 0;
        virtual void save(ActorId actorId, ActorSettings settings) const = 0;
    };
}