#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"

namespace CompanionsPath::OptionsView
{
    inline void Render(
        const ActorId& actorId,
        const Actor& actor,
        const Controller& controller,
        PendingAction& action)
    {
        const std::string tabLabel = Helper::MakeIdLabel(controller.text("ui.tab.options", "Options"), "OptionsTab");
        if (!ImGuiMCP::BeginTabItem(tabLabel.c_str())) {
            return;
        }

        ImGuiMCP::Spacing();

        ActorSettings settings{
            .syncLevelWithPlayer = actor.syncLevelWithPlayer,
            .levelMultiplier = actor.levelMultiplier,
            .minLevel = actor.minLevel,
            .maxLevel = actor.maxLevel
        };
        bool changed = false;

        changed |= ImGuiMCP::Checkbox(
            controller.text("ui.options.syncLevelWithPlayer", "Synchronize level with player").c_str(),
            &settings.syncLevelWithPlayer);

        ImGuiMCP::SetNextItemWidth(160.0f);
        changed |= ImGuiMCP::InputFloat(
            Helper::MakeIdLabel(controller.text("ui.options.levelMultiplier", "Level multiplier"), "LevelMultiplier").c_str(),
            &settings.levelMultiplier,
            0.1f,
            1.0f,
            "%.2f");

        ImGuiMCP::SetNextItemWidth(160.0f);
        changed |= ImGuiMCP::InputInt(
            Helper::MakeIdLabel(controller.text("ui.options.minLevel", "Minimum level"), "MinimumLevel").c_str(),
            &settings.minLevel);

        ImGuiMCP::SetNextItemWidth(160.0f);
        changed |= ImGuiMCP::InputInt(
            Helper::MakeIdLabel(controller.text("ui.options.maxLevel", "Maximum level (-1 for no limit)"), "MaximumLevel").c_str(),
            &settings.maxLevel);

        if (!std::isfinite(settings.levelMultiplier) || settings.levelMultiplier < 0.0f) {
            settings.levelMultiplier = actor.levelMultiplier;
        }

        settings.minLevel = (std::max)(1, settings.minLevel);
        if (settings.maxLevel < 0) {
            settings.maxLevel = -1;
        } else {
            settings.maxLevel = (std::max)(settings.minLevel, settings.maxLevel);
        }

        if (changed) {
            action.type = PendingAction::Type::SaveActorSettings;
            action.actorId = actorId;
            action.actorSettings = settings;
        }

        ImGuiMCP::EndTabItem();
    }
}
