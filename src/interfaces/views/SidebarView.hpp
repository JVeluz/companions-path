#pragma once

#include <string>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Model.hpp"
#include "interfaces/Style.hpp"

namespace CompanionsPath::SidebarView
{
    inline bool ActorHasRemainingPoints(const Actor& actor)
    {
        for (const auto& [poolId, pool] : actor.statPools) {
            (void)pool;
            if (actor.getRemainingStatPoolPoints(poolId) > 0) {
                return true;
            }
        }
        for (const auto& [poolId, pool] : actor.perkPools) {
            (void)pool;
            if (actor.getRemainingPerkPoolPoints(poolId) > 0) {
                return true;
            }
        }
        return false;
    }

    inline void RenderTooltip(
        const ActorId& actorId,
        const Actor& actor,
        const ActorMetadata* meta,
        const Controller& controller)
    {
        ImGuiMCP::BeginTooltip();

        const std::string levelLine = controller.text("ui.follower.level") + ": " + std::to_string(actor.getVirtualLevel());
        ImGuiMCP::TextUnformatted(levelLine.c_str());

        ImGuiMCP::Separator();

        const std::string idLine = controller.text("ui.common.id") + ": " + actorId;
        ImGuiMCP::TextDisabled("%s", idLine.c_str());

        const std::string raceValue = (meta != nullptr && !meta->race.empty())
            ? meta->race
            : controller.text("ui.common.none");
        const std::string raceLine = controller.text("ui.follower.race") + ": " + raceValue;
        ImGuiMCP::TextDisabled("%s", raceLine.c_str());

        const std::string tagsValue = (meta != nullptr && !meta->tags.empty())
            ? Helper::Join(meta->tags)
            : controller.text("ui.common.nonePlural");
        const std::string tagsLine = controller.text("ui.follower.tags") + ": " + tagsValue;
        ImGuiMCP::TextDisabled("%s", tagsLine.c_str());

        ImGuiMCP::EndTooltip();
    }

    inline void Render(const Controller& controller, PendingAction& action)
    {
        const Model& model = controller.state();

        if (ImGuiMCP::BeginChild("Sidebar", ImGuiMCP::ImVec2(0.0f, 0.0f), false)) {
            if (ImGuiMCP::Button(controller.text("ui.common.refresh").c_str(), ImGuiMCP::ImVec2(-1.0f, 0.0f))) {
                action.type = PendingAction::Type::RefreshAll;
            }
            if (ImGuiMCP::IsItemHovered()) {
                ImGuiMCP::SetTooltip("%s", controller.text("ui.common.refreshTooltip").c_str());
            }

            ImGuiMCP::Spacing();
            ImGuiMCP::Separator();
            ImGuiMCP::Spacing();

            for (const ActorId& actorId : model.followerIds) {
                const auto actorIt = model.actors.find(actorId);
                if (actorIt == model.actors.end()) {
                    continue;
                }

                const Actor& actor = actorIt->second;
                const auto metaIt = model.actorMetas.find(actorId);
                const ActorMetadata* meta = (metaIt != model.actorMetas.end()) ? &metaIt->second : nullptr;

                const bool isSelected = model.selectedActorId.has_value() && (*model.selectedActorId == actorId);
                const bool hasRemaining = ActorHasRemainingPoints(actor);
                const std::string& displayName = (meta != nullptr && !meta->name.empty()) ? meta->name : actorId;

                ImGuiMCP::PushID(actorId.c_str());

                if (hasRemaining) {
                    ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, Style::Palette::AccentGold());
                    ImGuiMCP::TextUnformatted("*");
                    ImGuiMCP::PopStyleColor();
                } else {
                    ImGuiMCP::TextDisabled(" ");
                }
                ImGuiMCP::SameLine(0.0f, 6.0f);

                if (ImGuiMCP::Selectable(displayName.c_str(), isSelected)) {
                    action.type = PendingAction::Type::SelectFollower;
                    action.actorId = actorId;
                }

                if (ImGuiMCP::IsItemHovered()) {
                    RenderTooltip(actorId, actor, meta, controller);
                }

                ImGuiMCP::PopID();
            }
        }
        ImGuiMCP::EndChild();
    }
}
