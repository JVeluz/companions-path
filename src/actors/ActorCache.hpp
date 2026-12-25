#pragma once

#include <map>

#include "domain/Actor.hpp"
#include "domain/ActorContext.hpp"
#include "domain/ActorFactory.hpp"
#include "domain/ActorProfile.hpp"
#include "domain/ActorProgress.hpp"
#include "types.hpp"

namespace CompanionsPath
{
    class ActorCache
    {
        mutable std::map<ActorId, Actor> _actors;

    public:
        bool contains(const ActorId& actorId) const
        {
            return _actors.contains(actorId);
        }

        void invalidate() const
        {
            _actors.clear();
        }

        void invalidate(const ActorId& actorId) const
        {
            _actors.erase(actorId);
        }

        Actor& get(const ActorId& actorId, const ActorContext& context)
        {
            Actor& actor = _actors.at(actorId);
            ActorFactory::applyContext(actor, context);
            return actor;
        }

        Actor& create(const ActorId& actorId, const ActorContext& context, const ActorProfile& profile, const ActorProgress& progress)
        {
            Actor actor = ActorFactory::create(actorId, profile, progress, context);
            auto [insertedIt, _] = _actors.insert_or_assign(actorId, std::move(actor));
            return insertedIt->second;
        }
    };
}