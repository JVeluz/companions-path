#pragma once

#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "types.hpp"
#include "domain/ActorProfile.hpp"

namespace CompanionsPath
{
    struct ActorProfileQuery
    {
        ActorId actorId;
        std::string race;
        std::vector<std::string> tags;
    };

    struct ActorProfilePatch
    {
        struct StatPatch
        {
            std::optional<float> valuePerPoint;
            std::optional<float> maxValue;
            std::optional<float> baseValue;
        };

        struct StatGroupPatch
        {
            std::optional<float> pointsPerLevel;
            std::map<StatId, StatPatch> items;
        };

        struct PerkGroupPatch
        {
            std::optional<float> pointsPerLevel;
            std::vector<PerkTreeId> items;
        };

        struct AbilityGroupPatch
        {
            std::optional<int> maxActive;
            std::vector<AbilityId> items;
        };

        bool reset = false;
        std::optional<bool> syncLevelWithPlayer;
        std::optional<float> levelMultiplier;
        std::optional<int> minLevel;
        std::optional<int> maxLevel;

        std::map<PoolId, StatGroupPatch> stats;
        std::map<PoolId, PerkGroupPatch> perks;
        std::map<AbilityGroupId, AbilityGroupPatch> abilities;
    };

    struct Profile
    {
        ActorProfilePatch base;
        std::map<std::string, ActorProfilePatch> overrides;

        ActorProfile resolve(const ActorProfileQuery& query) const
        {
            ActorProfile result{};
            _applyPatch(result, base);

            struct MatchedRule
            {
                int specificity;
                const ActorProfilePatch* patch;
            };

            std::vector<MatchedRule> matches;
            for (const auto& [selector, patch] : overrides) {
                if (_matchesSelector(selector, query)) {
                    matches.push_back(MatchedRule{
                        .specificity = _selectorSpecificity(selector),
                        .patch = &patch
                    });
                }
            }

            std::ranges::stable_sort(matches, [](const MatchedRule& a, const MatchedRule& b) {
                return a.specificity < b.specificity;
            });

            for (const auto& match : matches) {
                _applyPatch(result, *match.patch);
            }

            return result;
        }

    private:
        static bool _matchesSingleCondition(std::string_view token, const ActorProfileQuery& query)
        {
            const auto colonPos = token.find(':');
            if (colonPos == std::string_view::npos) {
                return false;
            }

            const std::string_view prefix = token.substr(0, colonPos);
            const std::string_view expected = token.substr(colonPos + 1);

            if (prefix == "tag")   return std::ranges::find(query.tags, expected) != query.tags.end();
            if (prefix == "race")  return query.race == expected;
            if (prefix == "actor") return query.actorId == expected;
            return false;
        }

        static bool _matchesSelector(std::string_view selector, const ActorProfileQuery& query)
        {
            if (selector.empty()) {
                return false;
            }

            std::size_t start = 0;
            while (start <= selector.size()) {
                const auto plusPos = selector.find('+', start);
                const std::string_view part = (plusPos == std::string_view::npos)
                    ? selector.substr(start)
                    : selector.substr(start, plusPos - start);

                if (!_matchesSingleCondition(part, query)) {
                    return false;
                }
                if (plusPos == std::string_view::npos) {
                    break;
                }
                start = plusPos + 1;
            }
            return true;
        }

        static int _selectorSpecificity(std::string_view selector)
        {
            int score = 0;
            std::size_t start = 0;
            while (start <= selector.size()) {
                const auto plusPos = selector.find('+', start);
                const std::string_view part = (plusPos == std::string_view::npos)
                    ? selector.substr(start)
                    : selector.substr(start, plusPos - start);

                if (part.starts_with("tag:"))        score += 1;
                else if (part.starts_with("race:"))  score += 2;
                else if (part.starts_with("actor:")) score += 4;

                if (plusPos == std::string_view::npos) {
                    break;
                }
                start = plusPos + 1;
            }
            return score;
        }

        static void _applyPatch(ActorProfile& target, const ActorProfilePatch& patch)
        {
            if (patch.reset) {
                target = ActorProfile{ .stats = {}, .perks = {}, .abilities = {} };
            }

            if (patch.syncLevelWithPlayer) target.syncLevelWithPlayer = *patch.syncLevelWithPlayer;
            if (patch.levelMultiplier)     target.levelMultiplier = *patch.levelMultiplier;
            if (patch.minLevel)            target.minLevel = *patch.minLevel;
            if (patch.maxLevel)            target.maxLevel = *patch.maxLevel;

            for (const auto& [groupId, groupPatch] : patch.stats) {
                auto& group = target.stats[groupId];
                if (groupPatch.pointsPerLevel) group.pointsPerLevel = *groupPatch.pointsPerLevel;
                for (const auto& [statId, statPatch] : groupPatch.items) {
                    auto& item = group.items[statId];
                    if (statPatch.valuePerPoint) item.valuePerPoint = *statPatch.valuePerPoint;
                    if (statPatch.maxValue)      item.maxValue = *statPatch.maxValue;
                    if (statPatch.baseValue)     target.baseValues[statId] = *statPatch.baseValue;
                }
            }

            for (const auto& [groupId, groupPatch] : patch.perks) {
                auto& group = target.perks[groupId];
                if (groupPatch.pointsPerLevel) group.pointsPerLevel = *groupPatch.pointsPerLevel;
                for (const PerkTreeId& treeId : groupPatch.items) {
                    group.items.try_emplace(treeId);
                }
            }

            for (const auto& [groupId, groupPatch] : patch.abilities) {
                auto& group = target.abilities[groupId];
                if (groupPatch.maxActive) group.maxActive = *groupPatch.maxActive;
                for (const auto& abilityId : groupPatch.items) {
                    if (std::ranges::find(group.items, abilityId) == group.items.end()) {
                        group.items.push_back(abilityId);
                    }
                }
            }
        }
    };
}