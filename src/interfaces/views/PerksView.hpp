#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Model.hpp"
#include "interfaces/Style.hpp"
#include "interfaces/views/PoolView.hpp"

namespace CompanionsPath::PerksView
{
    inline constexpr ImGuiMCP::ImU32 CanvasBg = IM_COL32(14, 16, 20, 190);

    inline constexpr ImGuiMCP::ImU32 LineActive = Style::Palette::AccentGoldU32(220);
    inline constexpr ImGuiMCP::ImU32 LineInactive = IM_COL32(105, 112, 125, 130);

    inline constexpr ImGuiMCP::ImU32 LockedFill = IM_COL32(30, 33, 40, 240);
    inline constexpr ImGuiMCP::ImU32 LockedFillHover = IM_COL32(48, 52, 62, 245);
    inline constexpr ImGuiMCP::ImU32 LockedBorder = IM_COL32(95, 102, 115, 210);
    inline constexpr ImGuiMCP::ImU32 LockedCore = IM_COL32(110, 118, 130, 180);

    inline constexpr ImGuiMCP::ImU32 UnlockedFill = IM_COL32(70, 56, 20, 250);
    inline constexpr ImGuiMCP::ImU32 UnlockedFillHover = IM_COL32(92, 74, 26, 255);
    inline constexpr ImGuiMCP::ImU32 UnlockedBorder = IM_COL32(255, 215, 80, 255);
    inline constexpr ImGuiMCP::ImU32 UnlockedCore = IM_COL32(255, 232, 140, 255);
    inline constexpr ImGuiMCP::ImU32 UnlockedGlow = Style::Palette::AccentGoldU32(45);
    inline constexpr ImGuiMCP::ImU32 UnlockedGlowHover = Style::Palette::AccentGoldU32(75);

    inline constexpr ImGuiMCP::ImU32 UnlockableFill = IM_COL32(40, 50, 66, 245);
    inline constexpr ImGuiMCP::ImU32 UnlockableFillHover = IM_COL32(56, 70, 92, 250);
    inline constexpr ImGuiMCP::ImU32 UnlockableBorder = IM_COL32(120, 155, 210, 235);
    inline constexpr ImGuiMCP::ImU32 UnlockableBorderHover = IM_COL32(170, 205, 255, 255);
    inline constexpr ImGuiMCP::ImU32 UnlockableCore = IM_COL32(175, 205, 250, 220);
    inline constexpr ImGuiMCP::ImU32 UnlockableGlow = IM_COL32(130, 175, 255, 30);
    inline constexpr ImGuiMCP::ImU32 UnlockableGlowHover = IM_COL32(130, 175, 255, 65);

    inline constexpr ImGuiMCP::ImU32 RankTextActive = IM_COL32(255, 215, 80, 245);
    inline constexpr ImGuiMCP::ImU32 RankTextInactive = IM_COL32(155, 162, 175, 210);

    enum class NodeState
    {
        Locked,
        Unlockable,
        Unlocked
    };

    struct NodeStyle
    {
        ImGuiMCP::ImU32 fill;
        ImGuiMCP::ImU32 border;
        ImGuiMCP::ImU32 core;
        ImGuiMCP::ImU32 glow;
        bool hasGlow;
    };

    struct CanvasLayout
    {
        ImGuiMCP::ImVec2 origin{};
        ImGuiMCP::ImVec2 avail{};
        float radius = 10.0f;
        float hitDiameter = 24.0f;
        std::vector<PerkId> perkIds;
        std::vector<ImGuiMCP::ImVec2> nodeCenters;
    };

    inline int GetSpentPointsInPool(const Actor& actor, const PoolId& poolId)
    {
        int spent = 0;
        for (const auto& [perkId, perk] : actor.perks) {
            (void)perkId;
            if (actor.perkTrees.contains(perk.perkTreeId) && actor.perkTrees.at(perk.perkTreeId).poolId == poolId) {
                spent += perk.spentPoints;
            }
        }
        return spent;
    }

    inline bool SectionHasRemaining(const Actor& actor)
    {
        for (const auto& [poolId, pool] : actor.perkPools) {
            (void)pool;
            if (actor.getRemainingPerkPoolPoints(poolId) > 0) {
                return true;
            }
        }
        return false;
    }

    inline std::string GetTreeDisplayName(
        const PerkTreeId& treeId,
        const PerkTree& tree,
        const Model& model,
        const Controller& controller)
    {
        if (!tree.associatedSkill.empty()) {
            const auto statIt = model.statMetas.find(tree.associatedSkill);
            if (statIt != model.statMetas.end()) {
                return controller.resolveStatLabel(statIt->second).first;
            }
        }
        return treeId;
    }

    inline NodeStyle ResolveNodeStyle(NodeState state, bool hovered)
    {
        if (state == NodeState::Unlocked) {
            return {
                hovered ? UnlockedFillHover : UnlockedFill,
                UnlockedBorder,
                UnlockedCore,
                hovered ? UnlockedGlowHover : UnlockedGlow,
                true
            };
        }

        if (state == NodeState::Unlockable) {
            return {
                hovered ? UnlockableFillHover : UnlockableFill,
                hovered ? UnlockableBorderHover : UnlockableBorder,
                UnlockableCore,
                hovered ? UnlockableGlowHover : UnlockableGlow,
                true
            };
        }

        return {
            hovered ? LockedFillHover : LockedFill,
            LockedBorder,
            LockedCore,
            0,
            false
        };
    }

    inline const ImGuiMCP::ImVec2* FindNodeCenter(const CanvasLayout& layout, const PerkId& perkId)
    {
        for (std::size_t i = 0; i < layout.perkIds.size(); ++i) {
            if (layout.perkIds[i] == perkId) {
                return &layout.nodeCenters[i];
            }
        }
        return nullptr;
    }

    inline CanvasLayout ComputeLayout(const std::vector<PerkId>& treePerkIds, const Model& model)
    {
        CanvasLayout layout{};
        if (treePerkIds.empty()) {
            return layout;
        }

        float minX = 0.0f;
        float maxX = 0.0f;
        float minY = 0.0f;
        float maxY = 0.0f;

        std::vector<float> posX;
        std::vector<float> posY;
        posX.reserve(treePerkIds.size());
        posY.reserve(treePerkIds.size());

        for (std::size_t i = 0; i < treePerkIds.size(); ++i) {
            const auto metaIt = model.perkMetas.find(treePerkIds[i]);
            const float x = (metaIt != model.perkMetas.end()) ? metaIt->second.horizontalPosition : 0.0f;
            const float y = (metaIt != model.perkMetas.end()) ? metaIt->second.verticalPosition : 0.0f;

            posX.push_back(x);
            posY.push_back(y);

            if (i == 0) {
                minX = maxX = x;
                minY = maxY = y;
            } else {
                minX = (std::min)(minX, x);
                maxX = (std::max)(maxX, x);
                minY = (std::min)(minY, y);
                maxY = (std::max)(maxY, y);
            }
        }

        layout.avail = ImGuiMCP::GetContentRegionAvail();
        const float spanX = (std::max)(1.0f, maxX - minX);
        const float spanY = (std::max)(1.0f, maxY - minY);

        const float cellW = layout.avail.x / (spanX + 1.5f);
        const float cellH = layout.avail.y / (spanY + 1.5f);
        layout.radius = std::clamp((std::min)(cellW, cellH) * 0.28f, 10.0f, 18.0f);
        layout.hitDiameter = layout.radius * 2.4f;

        const float rankBadgeWidth = ImGuiMCP::CalcTextSize("0/0").x + 8.0f;
        const float padLeft = layout.radius + 14.0f;
        const float padRight = layout.radius + rankBadgeWidth + 10.0f;
        const float padY = layout.radius + 16.0f;
        const float usableW = (std::max)(1.0f, layout.avail.x - padLeft - padRight);
        const float usableH = (std::max)(1.0f, layout.avail.y - (padY * 2.0f));

        layout.origin = ImGuiMCP::GetCursorScreenPos();
        layout.perkIds.reserve(treePerkIds.size());
        layout.nodeCenters.reserve(treePerkIds.size());

        for (std::size_t i = 0; i < treePerkIds.size(); ++i) {
            const float normX = (maxX > minX) ? ((posX[i] - minX) / spanX) : 0.5f;
            const float normY = (maxY > minY) ? (1.0f - ((posY[i] - minY) / spanY)) : 0.5f;

            layout.perkIds.push_back(treePerkIds[i]);
            layout.nodeCenters.push_back(ImGuiMCP::ImVec2(
                layout.origin.x + padLeft + (normX * usableW),
                layout.origin.y + padY + (normY * usableH)));
        }

        return layout;
    }

    inline NodeState ResolveNodeState(const Perk& perk, bool canIncrement)
    {
        if (perk.getValue() > 0) {
            return NodeState::Unlocked;
        }
        if (canIncrement) {
            return NodeState::Unlockable;
        }
        return NodeState::Locked;
    }

    inline void DrawConnections(
        ImGuiMCP::ImDrawList* drawList,
        const Actor& actor,
        const std::vector<PerkId>& treePerkIds,
        const CanvasLayout& layout)
    {
        for (std::size_t i = 0; i < treePerkIds.size(); ++i) {
            const Perk& perk = actor.perks.at(treePerkIds[i]);
            const ImGuiMCP::ImVec2& childCenter = layout.nodeCenters[i];
            const bool active = perk.getValue() > 0;

            for (const PerkId& parentId : perk.parents) {
                const ImGuiMCP::ImVec2* parentCenter = FindNodeCenter(layout, parentId);
                if (parentCenter == nullptr) {
                    continue;
                }

                ImGuiMCP::ImDrawListManager::AddLine(
                    drawList,
                    *parentCenter,
                    childCenter,
                    active ? LineActive : LineInactive,
                    active ? 2.5f : 1.5f);
            }
        }
    }

    inline void RenderPerkTooltip(
        const PerkId& perkId,
        const Perk& perk,
        const PerkTree& tree,
        const PerkMetadata* meta,
        bool canIncrement,
        bool canDecrement,
        const Controller& controller)
    {
        const Model& model = controller.state();
        const auto labels = meta != nullptr
            ? controller.resolvePerkLabel(*meta)
            : std::pair<std::string, std::string>{perkId, {}};
        const std::string& displayName = labels.first;
        const int currentRank = perk.getValue();

        ImGuiMCP::BeginTooltip();
        ImGuiMCP::TextUnformatted(displayName.c_str());

        if (currentRank > 0) {
            // ADAPT: afficher "currentRank/maxRank" si Perk.hpp expose maxRank / maxPoints
            const std::string rankText = "(" + std::to_string(currentRank) + ")";
            ImGuiMCP::SameLine();
            ImGuiMCP::TextDisabled("%s", rankText.c_str());
        }

        const int requiredSkill = perk.getRequiredSkillLevelForRank(currentRank + 1);
        if (requiredSkill > 0) {
            std::string reqLine = controller.text("ui.perks.requiredSkill") + ": " + std::to_string(requiredSkill);
            if (!tree.associatedSkill.empty()) {
                const auto statIt = model.statMetas.find(tree.associatedSkill);
                if (statIt != model.statMetas.end()) {
                    reqLine += " (" + controller.resolveStatLabel(statIt->second).first + ")";
                }
            }
            ImGuiMCP::TextDisabled("%s", reqLine.c_str());
        }

        if (!labels.second.empty()) {
            ImGuiMCP::Separator();
            ImGuiMCP::PushTextWrapPos(340.0f);
            ImGuiMCP::TextUnformatted(labels.second.c_str());
            ImGuiMCP::PopTextWrapPos();
        }

        ImGuiMCP::Separator();
        if (canIncrement) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.perks.leftClickUnlock").c_str());
        }
        if (canDecrement) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.perks.rightClickRemove").c_str());
        }
        const std::string idLine = controller.text("ui.common.id") + ": " + perkId;
        ImGuiMCP::TextDisabled("%s", idLine.c_str());
        ImGuiMCP::EndTooltip();
    }

    inline void DrawPerkNode(
        const ActorId& actorId,
        ImGuiMCP::ImDrawList* drawList,
        const PerkId& perkId,
        const Perk& perk,
        const PerkTree& tree,
        const PerkMetadata* meta,
        bool canIncrement,
        bool canDecrement,
        const ImGuiMCP::ImVec2& center,
        float radius,
        float hitDiameter,
        const Controller& controller,
        PendingAction& action)
    {
        ImGuiMCP::PushID(perkId.c_str());
        ImGuiMCP::SetCursorScreenPos(ImGuiMCP::ImVec2(center.x - (hitDiameter * 0.5f), center.y - (hitDiameter * 0.5f)));
        ImGuiMCP::InvisibleButton("##PerkNode", ImGuiMCP::ImVec2(hitDiameter, hitDiameter));

        const bool hovered = ImGuiMCP::IsItemHovered();
        if (ImGuiMCP::IsItemClicked(ImGuiMCP::ImGuiMouseButton_Left) && canIncrement) {
            action.type = PendingAction::Type::ModifyPerkPoints;
            action.actorId = actorId;
            action.perkId = perkId;
            action.delta = 1;
        } else if (ImGuiMCP::IsItemClicked(ImGuiMCP::ImGuiMouseButton_Right) && canDecrement) {
            action.type = PendingAction::Type::ModifyPerkPoints;
            action.actorId = actorId;
            action.perkId = perkId;
            action.delta = -1;
        }

        const NodeState state = ResolveNodeState(perk, canIncrement);
        const bool isUnlocked = (state == NodeState::Unlocked);
        const NodeStyle style = ResolveNodeStyle(state, hovered);
        const float drawRadius = hovered ? (radius + 2.0f) : radius;

        if (style.hasGlow) {
            ImGuiMCP::ImDrawListManager::AddCircleFilled(drawList, center, drawRadius + 4.5f, style.glow, 24);
        }

        ImGuiMCP::ImDrawListManager::AddCircleFilled(drawList, center, drawRadius, style.fill, 24);
        ImGuiMCP::ImDrawListManager::AddCircle(drawList, center, drawRadius, style.border, 24, isUnlocked ? 2.2f : 1.5f);
        ImGuiMCP::ImDrawListManager::AddCircleFilled(drawList, center, drawRadius * 0.32f, style.core, 16);

        const int currentRank = perk.getValue();
        if (currentRank > 0) {
            // ADAPT: remplacer par "currentRank/maxRank" si Perk.hpp expose maxRank / maxPoints
            const std::string rankTag = std::to_string(currentRank);
            ImGuiMCP::ImDrawListManager::AddText(
                drawList,
                ImGuiMCP::ImVec2(center.x + drawRadius + 3.0f, center.y - (ImGuiMCP::GetTextLineHeight() * 0.5f)),
                isUnlocked ? RankTextActive : RankTextInactive,
                rankTag.c_str());
        }

        if (hovered) {
            RenderPerkTooltip(perkId, perk, tree, meta, canIncrement, canDecrement, controller);
        }

        ImGuiMCP::PopID();
    }

    inline void RenderCanvas(
        const ActorId& actorId,
        const Actor& actor,
        const PerkTreeId& treeId,
        const PerkTree& tree,
        int remainingPoints,
        const Controller& controller,
        PendingAction& action)
    {
        const Model& model = controller.state();

        if (!ImGuiMCP::BeginChild("PerkCanvas", ImGuiMCP::ImVec2(0.0f, 0.0f), true, ImGuiMCP::ImGuiWindowFlags_NoScrollbar)) {
            ImGuiMCP::EndChild();
            return;
        }

        std::vector<PerkId> treePerkIds;
        for (const auto& [perkId, perk] : actor.perks) {
            if (perk.perkTreeId == treeId) {
                treePerkIds.push_back(perkId);
            }
        }

        if (treePerkIds.empty()) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.perks.emptyTree").c_str());
            ImGuiMCP::EndChild();
            return;
        }

        const CanvasLayout layout = ComputeLayout(treePerkIds, model);
        ImGuiMCP::ImDrawList* drawList = ImGuiMCP::GetWindowDrawList();

        ImGuiMCP::ImDrawListManager::AddRectFilled(
            drawList,
            layout.origin,
            ImGuiMCP::ImVec2(layout.origin.x + layout.avail.x, layout.origin.y + layout.avail.y),
            CanvasBg,
            4.0f,
            0);

        DrawConnections(drawList, actor, treePerkIds, layout);

        for (std::size_t i = 0; i < treePerkIds.size(); ++i) {
            const PerkId& perkId = treePerkIds[i];
            const Perk& perk = actor.perks.at(perkId);
            const auto metaIt = model.perkMetas.find(perkId);
            const PerkMetadata* meta = (metaIt != model.perkMetas.end()) ? &metaIt->second : nullptr;

            // ADAPT: ajouter un contrôle maxRank / maxPoints si défini dans Perk.hpp
            const bool canIncrement = (remainingPoints > 0) && actor.canAddPerkPoints(perkId, 1);
            const bool canDecrement = (perk.spentPoints > 0) && actor.canAddPerkPoints(perkId, -1);

            DrawPerkNode(
                actorId,
                drawList,
                perkId,
                perk,
                tree,
                meta,
                canIncrement,
                canDecrement,
                layout.nodeCenters[i],
                layout.radius,
                layout.hitDiameter,
                controller,
                action);
        }

        ImGuiMCP::EndChild();
    }

    inline void RenderTreeLayout(
        const ActorId& actorId,
        const Actor& actor,
        const PoolId& poolId,
        int remainingPoints,
        const Controller& controller,
        PendingAction& action)
    {
        const Model& model = controller.state();

        std::vector<PerkTreeId> poolTreeIds;
        for (const auto& [treeId, tree] : actor.perkTrees) {
            if (tree.poolId == poolId) {
                poolTreeIds.push_back(treeId);
            }
        }

        if (poolTreeIds.empty()) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.perks.noTreesAvailable").c_str());
            return;
        }

        std::size_t selectedIdx = 0;
        const auto savedIt = model.selectedPerkTrees.find(std::make_pair(actorId, poolId));
        if (savedIt != model.selectedPerkTrees.end()) {
            for (std::size_t i = 0; i < poolTreeIds.size(); ++i) {
                if (poolTreeIds[i] == savedIt->second) {
                    selectedIdx = i;
                    break;
                }
            }
        }

        const float availableHeight = (std::max)(220.0f, ImGuiMCP::GetContentRegionAvail().y);
        if (!ImGuiMCP::BeginTable("PerkLayout", 2, ImGuiMCP::ImGuiTableFlags_BordersInnerV, ImGuiMCP::ImVec2(0.0f, availableHeight))) {
            return;
        }

        ImGuiMCP::TableSetupColumn("TreeList", ImGuiMCP::ImGuiTableColumnFlags_WidthFixed, 175.0f);
        ImGuiMCP::TableSetupColumn("TreeCanvas", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch);
        ImGuiMCP::TableNextRow();

        ImGuiMCP::TableSetColumnIndex(0);
        if (ImGuiMCP::BeginChild("PerkTreeList", ImGuiMCP::ImVec2(0.0f, 0.0f), false)) {
            for (std::size_t i = 0; i < poolTreeIds.size(); ++i) {
                const PerkTreeId& treeId = poolTreeIds[i];
                const PerkTree& tree = actor.perkTrees.at(treeId);
                const std::string treeLabel = GetTreeDisplayName(treeId, tree, model, controller);

                ImGuiMCP::PushID(treeId.c_str());
                if (ImGuiMCP::Selectable(treeLabel.c_str(), selectedIdx == i)) {
                    action.type = PendingAction::Type::SelectPerkTree;
                    action.actorId = actorId;
                    action.poolId = poolId;
                    action.treeId = treeId;
                }
                ImGuiMCP::PopID();
            }
        }
        ImGuiMCP::EndChild();

        ImGuiMCP::TableSetColumnIndex(1);
        const PerkTreeId& currentTreeId = poolTreeIds[selectedIdx];
        const PerkTree& currentTree = actor.perkTrees.at(currentTreeId);
        ImGuiMCP::PushID(currentTreeId.c_str());
        RenderCanvas(actorId, actor, currentTreeId, currentTree, remainingPoints, controller, action);
        ImGuiMCP::PopID();

        ImGuiMCP::EndTable();
    }

    inline void Render(
        const ActorId& actorId,
        const Actor& actor,
        const Controller& controller,
        PendingAction& action)
    {
        const std::string tabLabel = Helper::MakeIdLabel(controller.text("ui.tab.perkTrees"), "PerksTab");
        if (!PoolView::BeginHighlightedTab(tabLabel, SectionHasRemaining(actor))) {
            return;
        }

        ImGuiMCP::Spacing();

        if (actor.perkPools.empty()) {
            ImGuiMCP::TextDisabled("%s", controller.text("ui.perks.noTreesAvailable").c_str());
            ImGuiMCP::EndTabItem();
            return;
        }

        const bool singlePool = actor.perkPools.size() == 1;
        if (!singlePool && !ImGuiMCP::BeginTabBar("PerkSubPoolsTabBar")) {
            ImGuiMCP::EndTabItem();
            return;
        }

        const int virtualLevel = actor.getVirtualLevel();

        for (const auto& [poolId, pool] : actor.perkPools) {
            const int remaining = actor.getRemainingPerkPoolPoints(poolId);
            const int spent = GetSpentPointsInPool(actor, poolId);

            PoolView::PoolHeader header;
            header.poolId = poolId;
            header.label = Helper::MakeIdLabel(controller.text("perkGroup." + poolId + ".name", poolId), poolId);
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
                PoolView::RenderPointsBar(header, controller, actorId, PendingAction::Type::RespecPerkPool, metrics.resetWidth, action);
                RenderTreeLayout(actorId, actor, poolId, remaining, controller, action);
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
