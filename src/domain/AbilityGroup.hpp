#pragma once

#include <vector>

#include "types.hpp"

namespace CompanionsPath 
{
    struct AbilityGroup
    {
        int maxActive = 1;
        std::vector<AbilityId> items{};
    };
}