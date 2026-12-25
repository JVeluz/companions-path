#pragma once

#include "types.hpp"

#include "domain/ActorProgress.hpp"

namespace CompanionsPath
{
    class ActorProgressRepository
    {
    public:
        virtual ~ActorProgressRepository() = default;
        virtual ActorProgress load(const ActorId& id) const = 0;
        virtual void save(const ActorId& id, ActorProgress progress) const = 0;
    };
}