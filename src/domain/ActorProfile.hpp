#pragma once

#include <map>
#include <vector>

#include "types.hpp"

namespace CompanionsPath
{
    struct ActorProfile
    {
        struct Stat
        {
            float valuePerPoint = 1.0f;
            float maxValue = -1.0f;
        };

        struct StatGroup
        {
            float pointsPerLevel = 1.0f;
            std::map<StatId, Stat> items{};
        };

        struct Perk
        {
            int maxValue = 1;
            int minSkillLevel = 0;
            std::vector<int> minSkillLevels{};
            std::vector<PerkId> parents{};
            std::vector<PerkId> children{};
        };

        struct PerkTree
        {
            StatId associatedSkill;
            std::map<PerkId, Perk> perks{};
        };

        struct PerkGroup
        {
            float pointsPerLevel = 1.0f;
            std::map<PerkTreeId, PerkTree> items{};
        };

        struct AbilityGroup
        {
            int maxActive = 1;
            std::vector<AbilityId> items{};
        };

        bool syncLevelWithPlayer = false;
        float levelMultiplier = 1.0f;
        int minLevel = 1;
        int maxLevel = -1;

        void fillDefaultPerkTrees(const std::map<PerkTreeId, PerkTree>& defaultPerkTrees)
        {
            for (auto& [_, perkGroup] : perks) {
                for (auto& [treeId, tree] : perkGroup.items) {
                    if (!tree.perks.empty()) {
                        continue;
                    }

                    const auto it = defaultPerkTrees.find(treeId);
                    if (it == defaultPerkTrees.end()) {
                        continue;
                    }

                    const StatId existingSkill = tree.associatedSkill;
                    tree = it->second;
                    if (!existingSkill.empty()) {
                        tree.associatedSkill = existingSkill;
                    }
                }
            }
        }

        std::map<StatId, float> baseValues = {};
        std::map<PerkId, int> basePerkValues = {};

        std::map<PoolId, StatGroup> stats{};
        /*
        std::map<PoolId, StatGroup> stats = {
            { "attributes", { 1.0f, {
                { "ActorValue:Health",  { 10.0f, -1.0f } },
                { "ActorValue:Magicka", { 10.0f, -1.0f } },
                { "ActorValue:Stamina", { 10.0f, -1.0f } }
            }}},
            { "skills", { 5.0f, {
                { "ActorValue:OneHanded",   { 1.0f, 100.0f } }, { "ActorValue:TwoHanded",   { 1.0f, 100.0f } },
                { "ActorValue:Marksman",    { 1.0f, 100.0f } }, { "ActorValue:Block",       { 1.0f, 100.0f } },
                { "ActorValue:Smithing",    { 1.0f, 100.0f } }, { "ActorValue:HeavyArmor",  { 1.0f, 100.0f } },
                { "ActorValue:LightArmor",  { 1.0f, 100.0f } }, { "ActorValue:Pickpocket",  { 1.0f, 100.0f } },
                { "ActorValue:Lockpicking", { 1.0f, 100.0f } }, { "ActorValue:Sneak",       { 1.0f, 100.0f } },
                { "ActorValue:Alchemy",     { 1.0f, 100.0f } }, { "ActorValue:Speechcraft", { 1.0f, 100.0f } },
                { "ActorValue:Alteration",  { 1.0f, 100.0f } }, { "ActorValue:Conjuration", { 1.0f, 100.0f } },
                { "ActorValue:Destruction", { 1.0f, 100.0f } }, { "ActorValue:Illusion",    { 1.0f, 100.0f } },
                { "ActorValue:Restoration", { 1.0f, 100.0f } }, { "ActorValue:Enchanting",  { 1.0f, 100.0f } }
            }}}
        };
        */

        std::map<PoolId, PerkGroup> perks{};
        /*
        std::map<PoolId, PerkGroup> perks = {
            { "main", { 1.0f, {
                { "PerkTree:OneHanded",   { "ActorValue:OneHanded" } },   { "PerkTree:TwoHanded",   { "ActorValue:TwoHanded" } },
                { "PerkTree:Marksman",    { "ActorValue:Marksman" } },    { "PerkTree:Block",       { "ActorValue:Block" } },
                { "PerkTree:Smithing",    { "ActorValue:Smithing" } },    { "PerkTree:HeavyArmor",  { "ActorValue:HeavyArmor" } },
                { "PerkTree:LightArmor",  { "ActorValue:LightArmor" } },  { "PerkTree:Pickpocket",  { "ActorValue:Pickpocket" } },
                { "PerkTree:Lockpicking", { "ActorValue:Lockpicking" } }, { "PerkTree:Sneak",       { "ActorValue:Sneak" } },
                { "PerkTree:Alchemy",     { "ActorValue:Alchemy" } },     { "PerkTree:Speechcraft", { "ActorValue:Speechcraft" } },
                { "PerkTree:Alteration",  { "ActorValue:Alteration" } },  { "PerkTree:Conjuration", { "ActorValue:Conjuration" } },
                { "PerkTree:Destruction", { "ActorValue:Destruction" } }, { "PerkTree:Illusion",    { "ActorValue:Illusion" } },
                { "PerkTree:Restoration", { "ActorValue:Restoration" } }, { "PerkTree:Enchanting",  { "ActorValue:Enchanting" } }
            }}}
        };
        */

        std::map<AbilityGroupId, AbilityGroup> abilities{};
        /*
        std::map<AbilityGroupId, AbilityGroup> abilities = {
            { "permanent", { -1, {
                "Skyrim.esm|0x10A766", // Agent of Dibella
                "Skyrim.esm|0x0CC79A", // Agent of Mara
                "Skyrim.esm|0x10EB60", // Ancient Knowledge
                "Skyrim.esm|0x0D397F", // Sailor's Repose
                "Skyrim.esm|0x0F5FFA"  // Dragon Infusion
            }}},
            { "paarthurnax", { 1, {
                "Skyrim.esm|0x0E8281", // Force Without Effort
                "Skyrim.esm|0x0E8282", // The Fire Within
                "Skyrim.esm|0x0E827D"  // Eternal Spirit
            }}},
            { "blackBookWindsOfChange", { 1, {
                "Dragonborn.esm|0x01E7EF", // Scholar's Insight
                "Dragonborn.esm|0x01E7F5", // Companion's Insight
                "Dragonborn.esm|0x01E7F3"  // Lover's Insight
            }}},
            { "blackBookSallowRegent", { 1, {
                "Dragonborn.esm|0x034834", // Seeker of Might
                "Dragonborn.esm|0x034837", // Seeker of Sorcery
                "Dragonborn.esm|0x034838"  // Seeker of Shadows
            }}},
            { "blackBookEpistolaryAcumen", { 1, {
                "Dragonborn.esm|0x02647B", // Dragonborn Force
                "Dragonborn.esm|0x02647D", // Dragonborn Flame
                "Dragonborn.esm|0x02647E"  // Dragonborn Frost
            }}},
            { "solstheimMisc", { 1, {
                "Dragonborn.esm|0x03BCFB", // Blessing of Azura
                "Dragonborn.esm|0x03BCFC", // Blessing of Boethiah
                "Dragonborn.esm|0x03BCFD", // Blessing of Mephala
                "Dragonborn.esm|0x0275B6", // Frostmoon Bloodlust
                "Dragonborn.esm|0x0275B8", // Frostmoon Howl
                "Dragonborn.esm|0x0275B7", // Frostmoon Instinct
                "Dragonborn.esm|0x0275B9", // Frostmoon Predator
                "Dragonborn.esm|0x027332", // Ahzidal's Genius
                "Dragonborn.esm|0x01BFEC", // Blessing of the Stag Prince
                "Dragonborn.esm|0x01961A", // Detect Ash Source
                "Dragonborn.esm|0x01BD0A", // Neloth's Health Boost
                "Dragonborn.esm|0x01C066", // Neloth's Memory Spell (1)
                "Dragonborn.esm|0x01C067"  // Neloth's Memory Spell (2)
            }}}
        };
        */
    };
}