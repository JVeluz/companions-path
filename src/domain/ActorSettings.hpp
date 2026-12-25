#pragma once

namespace CompanionsPath
{
    struct ActorSettings
    {
        bool syncLevelWithPlayer = false;
        float levelMultiplier = 1.0f;
        int minLevel = 1;
        int maxLevel = -1;
    };
}