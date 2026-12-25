#pragma once

#include <algorithm>
#include <string>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Style.hpp"
#include "types.hpp"

namespace CompanionsPath::PoolView
{
    struct PoolHeader
    {
        PoolId poolId;
        std::string label;
        int remaining = 0;
        int spent = 0;
        float gainRate = 0.0f;
        int nextPointLevel = 0;
        bool showBar = true;
        bool showSummary = true;
        bool showReset = true;
        bool isHighlighted = false;
    };

    inline int FindNextPointLevel(const Pool& pool, int currentLevel)
    {
        const int currentPoints = pool.getPoints(currentLevel);
        for (int lvl = currentLevel + 1; lvl <= currentLevel + 100; ++lvl) {
            if (pool.getPoints(lvl) > currentPoints) {
                return lvl;
            }
        }
        return 0;
    }

    inline bool BeginHighlightedTab(const std::string& label, bool highlight)
    {
        if (highlight) {
            ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Tab, Style::Palette::TabHighlight());
            ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_TabHovered, Style::Palette::TabHighlightHovered());
            ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_TabActive, Style::Palette::TabHighlightActive());
        }

        const bool isOpen = ImGuiMCP::BeginTabItem(label.c_str());

        if (highlight) {
            ImGuiMCP::PopStyleColor(3);
        }

        return isOpen;
    }

    inline void RenderPointsTooltip(const PoolHeader& pool, const Controller& controller)
    {
        ImGuiMCP::BeginTooltip();
        if (pool.gainRate > 0.0f) {
            const std::string gainLine = controller.text("ui.pool.gainRate") + ": " + Helper::FormatFloat(pool.gainRate);
            ImGuiMCP::TextUnformatted(gainLine.c_str());
        }
        const std::string spentLine = controller.text("ui.pool.spentTotal") + ": " + std::to_string(pool.spent);
        ImGuiMCP::TextDisabled("%s", spentLine.c_str());
        ImGuiMCP::EndTooltip();
    }

    inline void RenderPointsBar(
        const PoolHeader& pool,
        const Controller& controller,
        const ActorId& actorId,
        PendingAction::Type resetActionType,
        float resetWidth,
        PendingAction& action)
    {
        if (!pool.showBar) {
            return;
        }

        const float startX = ImGuiMCP::GetCursorPosX();
        const float availW = ImGuiMCP::GetContentRegionAvail().x;
        const bool hasRemaining = pool.remaining > 0;

        ImGuiMCP::BeginGroup();
        if (hasRemaining) {
            const std::string countText = std::to_string(pool.remaining);
            const std::string labelText = (pool.remaining == 1)
                ? controller.text("ui.pool.pointsAvailableSingular")
                : controller.text("ui.pool.pointsAvailablePlural");

            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, Style::Palette::AccentGold());
            ImGuiMCP::TextUnformatted(countText.c_str());
            ImGuiMCP::PopStyleColor();
            ImGuiMCP::SameLine(0.0f, 6.0f);
            ImGuiMCP::TextUnformatted(labelText.c_str());

            if (pool.nextPointLevel > 0) {
                ImGuiMCP::SameLine(0.0f, 8.0f);
                const std::string nextText = "(" + controller.text("ui.pool.nextPointShort") + " " + std::to_string(pool.nextPointLevel) + ")";
                ImGuiMCP::TextDisabled("%s", nextText.c_str());
            }
        } else if (pool.nextPointLevel > 0) {
            ImGuiMCP::AlignTextToFramePadding();
            const std::string nextText = controller.text("ui.pool.nextPointAtLevel") + " " + std::to_string(pool.nextPointLevel);
            ImGuiMCP::TextDisabled("%s", nextText.c_str());
        }
        ImGuiMCP::EndGroup();

        if (ImGuiMCP::IsItemHovered() && pool.showSummary) {
            RenderPointsTooltip(pool, controller);
        }

        if (pool.showReset) {
            const float rightX = startX + availW - resetWidth;
            if (pool.showSummary && rightX > ImGuiMCP::GetCursorPosX()) {
                ImGuiMCP::SameLine(rightX);
            } else if (!pool.showSummary) {
                ImGuiMCP::SetCursorPosX((std::max)(startX, rightX));
            }

            if (ImGuiMCP::Button(controller.text("ui.pool.reset").c_str(), ImGuiMCP::ImVec2(resetWidth, 0.0f))) {
                action.type = resetActionType;
                action.actorId = actorId;
                action.poolId = pool.poolId;
            }
            if (ImGuiMCP::IsItemHovered()) {
                ImGuiMCP::SetTooltip("%s", controller.text("ui.pool.resetTooltip").c_str());
            }
        }

        ImGuiMCP::Spacing();
    }

    inline void PushSectionStyle()
    {
        ImGuiMCP::PushStyleVar(ImGuiMCP::ImGuiStyleVar_CellPadding, ImGuiMCP::ImVec2(6.0f, 3.0f));
        ImGuiMCP::PushStyleVar(ImGuiMCP::ImGuiStyleVar_FramePadding, ImGuiMCP::ImVec2(4.0f, 2.0f));
    }

    inline void PopSectionStyle()
    {
        ImGuiMCP::PopStyleVar(2);
    }
}
