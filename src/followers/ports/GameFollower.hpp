#pragma once

#include <vector>

#include "types.hpp"

namespace CompanionsPath
{
    class GameFollower
    {
    public:
        virtual ~GameFollower() = default;
        virtual std::vector<ActorId> getIds() const = 0;
    };
}