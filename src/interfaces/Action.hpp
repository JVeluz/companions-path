#pragma once

#include <string>

#include "domain/ActorSettings.hpp"
#include "domain/Profile.hpp"
#include "types.hpp"

namespace CompanionsPath
{
    struct PendingAction
    {
        enum class Type
        {
            None,
            RefreshAll,
            SelectFollower,
            ModifyStatPoints,
            RespecStatPool,
            ModifyPerkPoints,
            RespecPerkPool,
            SelectPerkTree,
            ToggleAbility,
            ClearAbilityGroup,
            SaveActorSettings,
            SetProfileName,
            SaveBaseActorProfile
        };

        Type type = Type::None;
        ActorId actorId;
        PoolId poolId;
        StatId statId;
        PerkId perkId;
        PerkTreeId treeId;
        AbilityGroupId groupId;
        AbilityId abilityId;
        ActorSettings actorSettings;
        ActorProfilePatch baseActorProfile;
        std::string profileName;
        int delta = 0;
    };
}
