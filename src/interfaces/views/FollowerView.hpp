#pragma once

#include <RE/Skyrim.h>
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Model.hpp"
#include "interfaces/views/AbilitiesView.hpp"
#include "interfaces/views/OptionsView.hpp"
#include "interfaces/views/PerksView.hpp"
#include "interfaces/views/StatsView.hpp"

namespace CompanionsPath::FollowerView
{
    inline void Render(const Controller& controller, PendingAction& action)
    {
        const Model& model = controller.state();
        if (!model.selectedActorId.has_value()) {
            return;
        }

        const ActorId& actorId = *model.selectedActorId;
        const auto actorIt = model.actors.find(actorId);
        if (actorIt == model.actors.end()) {
            return;
        }

        const Actor& actor = actorIt->second;

        ImGuiMCP::PushID(actorId.c_str());

        if (ImGuiMCP::BeginTabBar("MainFollowerTabBar")) {
            StatsView::Render(actorId, actor, controller, action);
            PerksView::Render(actorId, actor, controller, action);
            AbilitiesView::Render(actorId, actor, controller, action);
            OptionsView::Render(actorId, actor, controller, action);

            ImGuiMCP::EndTabBar();
        }

        ImGuiMCP::PopID();
    }
}
