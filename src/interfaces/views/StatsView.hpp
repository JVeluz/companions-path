#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Model.hpp"
#include "interfaces/Style.hpp"
#include "interfaces/views/PoolView.hpp"

namespace CompanionsPath::StatsView
{
    inline int GetSpentPointsInPool(const Actor& actor, const PoolId& poolId)
    {
        int spent = 0;
        for (const auto& [statId, stat] : actor.stats) {
            (void)statId;
            if (stat.poolId == poolId) {
                spent += stat.spentPoints;
            }
        }
        return spent;
    }

    inline bool SectionHasRemaining(const Actor& actor)
    {
        for (const auto& [poolId, pool] : actor.statPools) {
            (void)pool;
            if (actor.getRemainingStatPoolPoints(poolId) > 0) {
                return true;
            }
        }
        return false;
    }

    inline bool CanDecrementStat(const Actor& actor, const StatId& statId, const Stat& stat)
    {
        if (stat.spentPoints <= 0) {
            return false;
        }

        const int minRequiredSkill = actor.getRequiredSkillLevelForActivePerks(statId);
        if (minRequiredSkill > 0 && stat.valuePerPoint > 0.0f) {
            const float maxRemovableValue = std::max(0.0f, stat.getValue() - static_cast<float>(minRequiredSkill));
            const int maxRemovablePoints = static_cast<int>(std::floor(maxRemovableValue / stat.valuePerPoint));
            return maxRemovablePoints > 0;
        }

        return true;
    }

    inline void RenderStatTooltip(const StatId& statId, const StatMetadata* meta, const Controller& controller)
    {
        ImGuiMCP::BeginTooltip();
        const std::string description = meta != nullptr
            ? controller.resolveStatLabel(*meta).second
            : std::string{};
        if (!description.empty()) {
            ImGuiMCP::PushTextWrapPos(340.0f);
            ImGuiMCP::TextUnformatted(description.c_str());
            ImGuiMCP::PopTextWrapPos();
            ImGuiMCP::Separator();
        }
        const std::string idLine = controller.text("ui.common.id") + ": " + statId;
        ImGuiMCP::TextDisabled("%s", idLine.c_str());
        ImGuiMCP::EndTooltip();
    }

    inline void RenderStepButton(
        const ActorId& actorId,
        const StatId& statId,
        const char* label,
        const ImGuiMCP::ImVec2& size,
        int delta,
        const std::string& tooltip,
        const std::string& shiftTooltip,
        PendingAction& action)
    {
        if (ImGuiMCP::Button(label, size)) {
            action.type = PendingAction::Type::ModifyStatPoints;
            action.actorId = actorId;
            action.statId = statId;
            action.delta = delta;
        }
        if (ImGuiMCP::IsItemHovered()) {
            ImGuiMCP::BeginTooltip();
            ImGuiMCP::TextUnformatted(tooltip.c_str());
            ImGuiMCP::Separator();
            ImGuiMCP::TextDisabled("%s", shiftTooltip.c_str());
            ImGuiMCP::EndTooltip();
        }
    }

    inline void RenderSectionTable(
        const ActorId& actorId,
        const Actor& actor,
        const PoolId& poolId,
        int remainingPoints,
        const Controller& controller,
        const Style::TableMetrics& metrics,
        PendingAction& action)
    {
        const Model& model = controller.state();

        constexpr auto flags = ImGuiMCP::ImGuiTableFlags_RowBg |
                               ImGuiMCP::ImGuiTableFlags_BordersInnerH |
                               ImGuiMCP::ImGuiTableFlags_ScrollY;
        const float height = (std::max)(150.0f, ImGuiMCP::GetContentRegionAvail().y);

        if (!ImGuiMCP::BeginTable("StatsTable", 3, flags, ImGuiMCP::ImVec2(0.0f, height))) {
            return;
        }

        ImGuiMCP::TableSetupColumn(controller.text("ui.stats.column.stat").c_str(), ImGuiMCP::ImGuiTableColumnFlags_WidthStretch);
        ImGuiMCP::TableSetupColumn(controller.text("ui.stats.column.value").c_str(), ImGuiMCP::ImGuiTableColumnFlags_WidthFixed, Style::TableMetrics::valueColWidth);
        ImGuiMCP::TableSetupColumn(controller.text("ui.stats.column.points").c_str(), ImGuiMCP::ImGuiTableColumnFlags_WidthFixed, metrics.controlsColWidth);

        const ImGuiMCP::ImVec2 btnSize(metrics.btnSide, metrics.btnSide);
        const int step = ImGuiMCP::GetIO()->KeyShift ? 5 : 1;

        const std::string addTooltip = controller.text("ui.stats.addPoint");
        const std::string addShiftTooltip = controller.text("ui.stats.addPointShift");
        const std::string removeTooltip = controller.text("ui.stats.removePoint");
        const std::string removeShiftTooltip = controller.text("ui.stats.removePointShift");

        for (const auto& [statId, stat] : actor.stats) {
            if (stat.poolId != poolId) {
                continue;
            }

            const auto metaIt = model.statMetas.find(statId);
            const StatMetadata* meta = (metaIt != model.statMetas.end()) ? &metaIt->second : nullptr;
            const auto labels = meta != nullptr
                ? controller.resolveStatLabel(*meta)
                : std::pair<std::string, std::string>{statId, {}};
            const std::string& displayName = labels.first;

            const std::string valueText = Helper::FormatFloat(stat.getValue());
            const std::string spentText = std::to_string(stat.spentPoints);
            // ADAPT: ajouter un éventuel plafond maxPoints/maxValue si défini dans Stat.hpp
            const bool canIncrement = remainingPoints > 0;
            const bool canDecrement = CanDecrementStat(actor, statId, stat);

            ImGuiMCP::PushID(statId.c_str());
            ImGuiMCP::TableNextRow();

            ImGuiMCP::TableSetColumnIndex(0);
            ImGuiMCP::AlignTextToFramePadding();
            ImGuiMCP::TextUnformatted(displayName.c_str());
            if (ImGuiMCP::IsItemHovered()) {
                RenderStatTooltip(statId, meta, controller);
            }

            ImGuiMCP::TableSetColumnIndex(1);
            ImGuiMCP::AlignTextToFramePadding();
            const float offset = ImGuiMCP::GetContentRegionAvail().x - ImGuiMCP::CalcTextSize(valueText.c_str()).x;
            if (offset > 0.0f) {
                ImGuiMCP::SetCursorPosX(ImGuiMCP::GetCursorPosX() + offset);
            }
            ImGuiMCP::TextUnformatted(valueText.c_str());

            ImGuiMCP::TableSetColumnIndex(2);
            if (canDecrement) {
                RenderStepButton(actorId, statId, "-", btnSize, -step, removeTooltip, removeShiftTooltip, action);
            } else {
                ImGuiMCP::Dummy(btnSize);
            }

            const float ptsW = ImGuiMCP::CalcTextSize(spentText.c_str()).x;
            const float padL = (std::max)(0.0f, (Style::TableMetrics::centerWidth - ptsW) * 0.5f);
            const float padR = (std::max)(0.0f, Style::TableMetrics::centerWidth - ptsW - padL);

            ImGuiMCP::SameLine(0.0f, Style::TableMetrics::gap + padL);
            ImGuiMCP::AlignTextToFramePadding();
            if (stat.spentPoints > 0) {
                ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, Style::Palette::AccentGold());
                ImGuiMCP::TextUnformatted(spentText.c_str());
                ImGuiMCP::PopStyleColor();
            } else {
                ImGuiMCP::TextDisabled("%s", spentText.c_str());
            }

            ImGuiMCP::SameLine(0.0f, padR + Style::TableMetrics::gap);
            if (canIncrement) {
                RenderStepButton(actorId, statId, "+", btnSize, step, addTooltip, addShiftTooltip, action);
            } else {
                ImGuiMCP::Dummy(btnSize);
            }

            ImGuiMCP::PopID();
        }

        ImGuiMCP::EndTable();
    }

    inline void Render(
        const ActorId& actorId,
        const Actor& actor,
        const Controller& controller,
        PendingAction& action)
    {
        const std::string tabLabel = Helper::MakeIdLabel(controller.text("ui.tab.stats"), "StatsTab");
        if (!PoolView::BeginHighlightedTab(tabLabel, SectionHasRemaining(actor))) {
            return;
        }

        ImGuiMCP::Spacing();

        if (actor.statPools.empty()) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.stats.empty").c_str());
            ImGuiMCP::EndTabItem();
            return;
        }

        const bool singlePool = actor.statPools.size() == 1;
        if (!singlePool && !ImGuiMCP::BeginTabBar("StatSubPoolsTabBar")) {
            ImGuiMCP::EndTabItem();
            return;
        }

        const int virtualLevel = actor.getVirtualLevel();

        for (const auto& [poolId, pool] : actor.statPools) {
            const int remaining = actor.getRemainingStatPoolPoints(poolId);
            const int spent = GetSpentPointsInPool(actor, poolId);

            PoolView::PoolHeader header;
            header.poolId = poolId;
            header.label = Helper::MakeIdLabel(controller.text("statGroup." + poolId + ".name", poolId), poolId);
            header.remaining = remaining;
            header.spent = spent;
            header.gainRate = pool.pointsPerLevel;
            header.nextPointLevel = PoolView::FindNextPointLevel(pool, virtualLevel);
            header.showReset = spent > 0;
            header.isHighlighted = remaining > 0;

            ImGuiMCP::PushID(poolId.c_str());

            bool open = true;
            if (!singlePool) {
                open = PoolView::BeginHighlightedTab(header.label, header.isHighlighted);
            }

            if (open) {
                if (!singlePool) {
                    ImGuiMCP::Spacing();
                }

                PoolView::PushSectionStyle();
                const Style::TableMetrics metrics = Style::TableMetrics::Compute();
                PoolView::RenderPointsBar(header, controller, actorId, PendingAction::Type::RespecStatPool, metrics.resetWidth, action);
                RenderSectionTable(actorId, actor, poolId, remaining, controller, metrics, action);
                PoolView::PopSectionStyle();

                if (!singlePool) {
                    ImGuiMCP::EndTabItem();
                }
            }

            ImGuiMCP::PopID();
        }

        if (!singlePool) {
            ImGuiMCP::EndTabBar();
        }

        ImGuiMCP::EndTabItem();
    }
}
