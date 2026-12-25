#pragma once

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"

namespace CompanionsPath::Style
{
    namespace Palette
    {
        inline ImGuiMCP::ImVec4 AccentGold() { return ImGuiMCP::ImVec4(1.0f, 0.82f, 0.28f, 1.0f); }
        inline ImGuiMCP::ImVec4 WarningAmber() { return ImGuiMCP::ImVec4(1.0f, 0.78f, 0.35f, 1.0f); }

        inline ImGuiMCP::ImVec4 TabHighlight() { return ImGuiMCP::ImVec4(0.36f, 0.29f, 0.12f, 0.85f); }
        inline ImGuiMCP::ImVec4 TabHighlightHovered() { return ImGuiMCP::ImVec4(0.48f, 0.39f, 0.16f, 0.95f); }
        inline ImGuiMCP::ImVec4 TabHighlightActive() { return ImGuiMCP::ImVec4(0.44f, 0.35f, 0.14f, 1.00f); }

        inline constexpr ImGuiMCP::ImU32 AccentGoldU32(int alpha = 255)
        {
            return IM_COL32(255, 209, 71, alpha);
        }
    }

    struct TableMetrics
    {
        static constexpr float valueColWidth = 42.0f;
        static constexpr float centerWidth = 34.0f;
        static constexpr float gap = 4.0f;

        float btnSide = 0.0f;
        float controlsColWidth = 0.0f;
        float resetWidth = 0.0f;

        static TableMetrics Compute()
        {
            TableMetrics metrics{};
            metrics.btnSide = ImGuiMCP::GetFrameHeight();
            metrics.controlsColWidth = (metrics.btnSide * 2.0f) + centerWidth + (gap * 2.0f);
            metrics.resetWidth = valueColWidth + 12.0f + metrics.controlsColWidth;
            return metrics;
        }
    };
}