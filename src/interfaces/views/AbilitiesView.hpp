#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Model.hpp"
#include "interfaces/Style.hpp"

namespace CompanionsPath::AbilitiesView
{
    inline bool IsAbilityOwned(const Model& model, const AbilityId& abilityId)
    {
        const auto abilityIt = model.playerAbilityOwnership.find(abilityId);
        if (abilityIt == model.playerAbilityOwnership.end()) {
            return true;
        }
        return abilityIt->second;
    }

    inline void RenderAbilityTooltip(
        const AbilityId& abilityId,
        const AbilityMetadata* meta,
        bool showNotOwnedWarning,
        const Controller& controller)
    {
        const std::string& displayName = (meta != nullptr && !meta->displayName.empty()) ? meta->displayName : abilityId;

        ImGuiMCP::BeginTooltip();
        ImGuiMCP::TextUnformatted(displayName.c_str());

        if (meta != nullptr && !meta->description.empty()) {
            ImGuiMCP::Separator();
            ImGuiMCP::PushTextWrapPos(360.0f);
            ImGuiMCP::TextUnformatted(meta->description.c_str());
            ImGuiMCP::PopTextWrapPos();
        }

        if (showNotOwnedWarning) {
            ImGuiMCP::Separator();
            ImGuiMCP::PushTextWrapPos(360.0f);
            ImGuiMCP::TextColored(Style::Palette::WarningAmber(), "%s", controller.text("ui.abilities.notOwnedByPlayer").c_str());
            ImGuiMCP::PopTextWrapPos();
        }

        ImGuiMCP::Separator();
        const std::string idLine = controller.text("ui.common.id") + ": " + abilityId;
        ImGuiMCP::TextDisabled("%s", idLine.c_str());
        ImGuiMCP::EndTooltip();
    }

    inline void RenderAbilityItem(
        const ActorId& actorId,
        const AbilityGroupId& groupId,
        bool isSingleChoice,
        const AbilityId& abilityId,
        bool isActive,
        bool isDisabled,
        bool isOwned,
        const Controller& controller,
        PendingAction& action)
    {
        const Model& model = controller.state();
        const auto metaIt = model.abilityMetas.find(abilityId);
        const AbilityMetadata* meta = (metaIt != model.abilityMetas.end()) ? &metaIt->second : nullptr;
        const std::string& displayName = (meta != nullptr && !meta->displayName.empty()) ? meta->displayName : abilityId;
        const bool showNotOwnedWarning = isActive && !isOwned;

        ImGuiMCP::PushID(abilityId.c_str());

        if (isDisabled) {
            ImGuiMCP::BeginDisabled();
        }

        bool toggled = false;
        if (isSingleChoice) {
            toggled = ImGuiMCP::RadioButton(displayName.c_str(), isActive);
        } else {
            bool checked = isActive;
            toggled = ImGuiMCP::Checkbox(displayName.c_str(), &checked);
        }

        if (toggled) {
            action.type = PendingAction::Type::ToggleAbility;
            action.actorId = actorId;
            action.groupId = groupId;
            action.abilityId = abilityId;
        }

        if (isDisabled) {
            ImGuiMCP::EndDisabled();
        }

        if (ImGuiMCP::IsItemHovered(ImGuiMCP::ImGuiHoveredFlags_AllowWhenDisabled)) {
            RenderAbilityTooltip(abilityId, meta, showNotOwnedWarning, controller);
        }

        if (showNotOwnedWarning) {
            ImGuiMCP::SameLine();
            ImGuiMCP::TextDisabled("(*)");
        }

        ImGuiMCP::Spacing();
        ImGuiMCP::PopID();
    }

    inline void RenderGroup(
        const ActorId& actorId,
        const Actor& actor,
        const AbilityGroupId& groupId,
        const AbilityGroup& group,
        const std::vector<AbilityId>& visibleItems,
        const Controller& controller,
        PendingAction& action)
    {
        const Model& model = controller.state();

        ImGuiMCP::PushID(groupId.c_str());

        ImGuiMCP::AlignTextToFramePadding();
        const std::string groupLabel = controller.text("abilityGroup." + groupId + ".name", groupId);
        ImGuiMCP::TextUnformatted(groupLabel.c_str());

        const int activeCount = actor.getActiveAbilityCount(groupId);
        if (group.maxActive > 0) {
            const std::string countText = "(" + std::to_string(activeCount) + "/" + std::to_string(group.maxActive) + ")";
            ImGuiMCP::SameLine();
            ImGuiMCP::TextDisabled("%s", countText.c_str());
        }

        if (activeCount > 0) {
            ImGuiMCP::SameLine();
            if (ImGuiMCP::SmallButton(controller.text("ui.abilities.clearGroup").c_str())) {
                action.type = PendingAction::Type::ClearAbilityGroup;
                action.actorId = actorId;
                action.groupId = groupId;
            }
        }

        ImGuiMCP::Spacing();

        const bool isSingleChoice = (group.maxActive == 1);
        for (const AbilityId& abilityId : visibleItems) {
            const bool isActive = actor.activeAbilities.contains(abilityId);
            const bool isOwned = IsAbilityOwned(model, abilityId);
            const bool isDisabled = !isActive && !actor.canActivateAbility(groupId, abilityId);

            RenderAbilityItem(
                actorId,
                groupId,
                isSingleChoice,
                abilityId,
                isActive,
                isDisabled,
                isOwned,
                controller,
                action);
        }

        ImGuiMCP::PopID();
    }

    inline void Render(
        const ActorId& actorId,
        const Actor& actor,
        const Controller& controller,
        PendingAction& action)
    {
        const Model& model = controller.state();
        const std::string tabLabel = Helper::MakeIdLabel(controller.text("ui.tab.abilities"), "AbilitiesTab");
        if (!ImGuiMCP::BeginTabItem(tabLabel.c_str())) {
            return;
        }

        ImGuiMCP::Spacing();

        std::size_t renderedGroups = 0;
        for (const auto& [groupId, group] : actor.abilityGroups) {
            std::vector<AbilityId> visibleItems;
            for (const AbilityId& abilityId : group.items) {
                const bool isActive = actor.activeAbilities.contains(abilityId);
                const bool isOwned = IsAbilityOwned(model, abilityId);
                if (isActive || isOwned) {
                    visibleItems.push_back(abilityId);
                }
            }

            if (visibleItems.empty()) {
                continue;
            }

            if (renderedGroups > 0) {
                ImGuiMCP::Spacing();
                ImGuiMCP::Separator();
                ImGuiMCP::Spacing();
            }

            RenderGroup(actorId, actor, groupId, group, visibleItems, controller, action);
            ++renderedGroups;
        }

        if (renderedGroups == 0) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.abilities.emptyTitle").c_str());
        }

        ImGuiMCP::EndTabItem();
    }
}
