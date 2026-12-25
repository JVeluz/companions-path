#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"

namespace CompanionsPath::GlobalSettingsView
{
    inline float DefaultStatPoolPointsPerLevel(const PoolId& poolId)
    {
        static const ActorProfile defaults;
        const auto poolIt = defaults.stats.find(poolId);
        return poolIt == defaults.stats.end() ? 1.0f : poolIt->second.pointsPerLevel;
    }

    inline float DefaultPerkPoolPointsPerLevel(const PoolId& poolId)
    {
        static const ActorProfile defaults;
        const auto poolIt = defaults.perks.find(poolId);
        return poolIt == defaults.perks.end() ? 1.0f : poolIt->second.pointsPerLevel;
    }

    inline bool RenderPointsPerLevelControl(
        std::optional<float>& configuredValue,
        float defaultValue,
        const Controller& controller)
    {
        bool changed = false;
        float pointsPerLevel = configuredValue.value_or(defaultValue);
        const float step = ImGuiMCP::GetIO()->KeyShift ? 1.0f : 0.1f;

        if (ImGuiMCP::SmallButton("-")) {
            pointsPerLevel = (std::max)(0.0f, pointsPerLevel - step);
            changed = true;
        }
        ImGuiMCP::SameLine();

        const std::string pointsPerLevelLabel = controller.text("ui.globalSettings.pointsPerLevel", "Points per level");
        ImGuiMCP::SetNextItemWidth(90.0f);
        if (ImGuiMCP::InputFloat(
                    "##PointsPerLevel",
                    &pointsPerLevel,
                    0.0f,
                    0.0f,
                    "%.2f") &&
            std::isfinite(pointsPerLevel)) {
            pointsPerLevel = (std::max)(0.0f, pointsPerLevel);
            changed = true;
        }
        if (ImGuiMCP::IsItemHovered()) {
            ImGuiMCP::SetTooltip("%s", pointsPerLevelLabel.c_str());
        }

        ImGuiMCP::SameLine();
        if (ImGuiMCP::SmallButton("+")) {
            pointsPerLevel += step;
            changed = true;
        }

        if (changed) {
            configuredValue = pointsPerLevel;
        }
        return changed;
    }

    inline bool RenderStatPools(
        ActorProfilePatch& baseProfile,
        const Controller& controller)
    {
        constexpr auto flags = ImGuiMCP::ImGuiTableFlags_RowBg |
                               ImGuiMCP::ImGuiTableFlags_BordersInnerH |
                               ImGuiMCP::ImGuiTableFlags_BordersOuter;
        if (!ImGuiMCP::BeginTable("StatPoolSettings", 2, flags)) {
            return false;
        }

        ImGuiMCP::TableSetupColumn("", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch);
        ImGuiMCP::TableSetupColumn(
            controller.text("ui.globalSettings.pointsPerLevel", "Points per level").c_str(),
            ImGuiMCP::ImGuiTableColumnFlags_WidthFixed,
            260.0f);
        ImGuiMCP::TableHeadersRow();

        bool changed = false;
        for (auto& [poolId, pool] : baseProfile.stats) {
            ImGuiMCP::PushID(poolId.c_str());
            ImGuiMCP::TableNextRow();

            ImGuiMCP::TableSetColumnIndex(0);
            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::Text("%s", controller.text("statGroup." + poolId + ".name", poolId).c_str());

            ImGuiMCP::TableSetColumnIndex(1);
            changed |= RenderPointsPerLevelControl(
                pool.pointsPerLevel,
                DefaultStatPoolPointsPerLevel(poolId),
                controller);

            ImGuiMCP::PopID();
        }

        ImGuiMCP::EndTable();
        return changed;
    }

    inline bool RenderPerkPools(
        ActorProfilePatch& baseProfile,
        const Controller& controller)
    {
        constexpr auto flags = ImGuiMCP::ImGuiTableFlags_RowBg |
                               ImGuiMCP::ImGuiTableFlags_BordersInnerH |
                               ImGuiMCP::ImGuiTableFlags_BordersOuter;
        if (!ImGuiMCP::BeginTable("PerkPoolSettings", 2, flags)) {
            return false;
        }

        ImGuiMCP::TableSetupColumn("", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch);
        ImGuiMCP::TableSetupColumn(
            controller.text("ui.globalSettings.pointsPerLevel", "Points per level").c_str(),
            ImGuiMCP::ImGuiTableColumnFlags_WidthFixed,
            260.0f);
        ImGuiMCP::TableHeadersRow();

        bool changed = false;
        for (auto& [poolId, pool] : baseProfile.perks) {
            ImGuiMCP::PushID(poolId.c_str());
            ImGuiMCP::TableNextRow();

            ImGuiMCP::TableSetColumnIndex(0);
            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::Text("%s", controller.text("perkGroup." + poolId + ".name", poolId).c_str());

            ImGuiMCP::TableSetColumnIndex(1);
            changed |= RenderPointsPerLevelControl(
                pool.pointsPerLevel,
                DefaultPerkPoolPointsPerLevel(poolId),
                controller);

            ImGuiMCP::PopID();
        }

        ImGuiMCP::EndTable();
        return changed;
    }

    inline void Render(
        const Controller& controller,
        const std::vector<std::string>& profileNames,
        PendingAction& action)
    {
        const std::string& currentProfile = controller.profileName();
        if (profileNames.empty()) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.globalSettings.noProfiles", "No profiles found.").c_str());
            ImGuiMCP::Text("%s", currentProfile.c_str());
            return;
        }

        const bool currentProfileExists = std::find(profileNames.begin(), profileNames.end(), currentProfile) != profileNames.end();
        ActorProfilePatch baseProfile = controller.loadBaseActorProfile(currentProfile);
        bool changed = false;

        ImGuiMCP::Spacing();
        if (ImGuiMCP::BeginTabBar("GlobalSettingsTabs")) {
            if (ImGuiMCP::BeginTabItem(controller.text("ui.globalSettings.general", "General").c_str())) {
                const std::string label = Helper::MakeIdLabel(
                    controller.text("ui.globalSettings.profile", "Active profile"),
                    "ProfileName");

                if (ImGuiMCP::BeginCombo(label.c_str(), currentProfile.c_str())) {
                    for (const std::string& profileName : profileNames) {
                        const bool isSelected = profileName == currentProfile;
                        if (ImGuiMCP::Selectable(profileName.c_str(), isSelected)) {
                            action.type = PendingAction::Type::SetProfileName;
                            action.profileName = profileName;
                        }
                        if (isSelected) {
                            ImGuiMCP::SetItemDefaultFocus();
                        }
                    }
                    ImGuiMCP::EndCombo();
                }

                if (!currentProfileExists) {
                    ImGuiMCP::TextDisabled("%s", controller.text("ui.globalSettings.profileUnavailable", "The active profile is not available. Select an existing profile to edit it.").c_str());
                }

                ImGuiMCP::Spacing();
                ImGuiMCP::BeginDisabled(!currentProfileExists || action.type == PendingAction::Type::SetProfileName);

                bool syncLevelWithPlayer = baseProfile.syncLevelWithPlayer.value_or(false);
                if (ImGuiMCP::Checkbox(
                        controller.text("ui.options.syncLevelWithPlayer", "Synchronize level with player").c_str(),
                        &syncLevelWithPlayer)) {
                    baseProfile.syncLevelWithPlayer = syncLevelWithPlayer;
                    changed = true;
                }

                float levelMultiplier = baseProfile.levelMultiplier.value_or(1.0f);
                ImGuiMCP::SetNextItemWidth(160.0f);
                if (ImGuiMCP::InputFloat(
                        Helper::MakeIdLabel(controller.text("ui.options.levelMultiplier", "Level multiplier"), "LevelMultiplier").c_str(),
                        &levelMultiplier,
                        0.1f,
                        1.0f,
                        "%.2f") &&
                    std::isfinite(levelMultiplier)) {
                    baseProfile.levelMultiplier = levelMultiplier;
                    changed = true;
                }

                int minLevel = baseProfile.minLevel.value_or(1);
                ImGuiMCP::SetNextItemWidth(160.0f);
                if (ImGuiMCP::InputInt(
                        Helper::MakeIdLabel(controller.text("ui.options.minLevel", "Minimum level"), "MinimumLevel").c_str(),
                        &minLevel)) {
                    baseProfile.minLevel = (std::max)(1, minLevel);
                    changed = true;
                }

                int maxLevel = baseProfile.maxLevel.value_or(-1);
                ImGuiMCP::SetNextItemWidth(160.0f);
                if (ImGuiMCP::InputInt(
                        Helper::MakeIdLabel(controller.text("ui.options.maxLevel", "Maximum level (-1 for no limit)"), "MaximumLevel").c_str(),
                        &maxLevel)) {
                    baseProfile.maxLevel = maxLevel < 0 ? -1 : (std::max)(baseProfile.minLevel.value_or(1), maxLevel);
                    changed = true;
                }

                if (baseProfile.minLevel) {
                    baseProfile.minLevel = (std::max)(1, *baseProfile.minLevel);
                }
                if (baseProfile.maxLevel) {
                    baseProfile.maxLevel = *baseProfile.maxLevel < 0
                        ? -1
                        : (std::max)(baseProfile.minLevel.value_or(1), *baseProfile.maxLevel);
                }

                ImGuiMCP::EndDisabled();
                ImGuiMCP::EndTabItem();
            }

            if (ImGuiMCP::BeginTabItem(controller.text("ui.globalSettings.stats", "Stats").c_str())) {
                ImGuiMCP::BeginDisabled(!currentProfileExists);
                changed |= RenderStatPools(baseProfile, controller);
                ImGuiMCP::EndDisabled();
                ImGuiMCP::EndTabItem();
            }

            if (ImGuiMCP::BeginTabItem(controller.text("ui.globalSettings.perks", "Perks").c_str())) {
                ImGuiMCP::BeginDisabled(!currentProfileExists);
                changed |= RenderPerkPools(baseProfile, controller);
                ImGuiMCP::EndDisabled();
                ImGuiMCP::EndTabItem();
            }

            ImGuiMCP::EndTabBar();
        }

        if (changed && action.type != PendingAction::Type::SetProfileName) {
            action.type = PendingAction::Type::SaveBaseActorProfile;
            action.profileName = currentProfile;
            action.baseActorProfile = std::move(baseProfile);
        }
    }
}
