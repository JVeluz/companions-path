#pragma once

#include <RE/Skyrim.h>
#include "Context.hpp"
#include "SKSEMenuFramework.h"
#include "interfaces/Action.hpp"
#include "interfaces/Controller.hpp"
#include "interfaces/Helper.hpp"
#include "interfaces/Model.hpp"
#include "interfaces/views/FollowerView.hpp"
#include "interfaces/views/GlobalSettingsView.hpp"
#include "interfaces/views/SidebarView.hpp"

namespace CompanionsPath::View
{
    inline void __stdcall RenderFollowersMenu()
    {
        if (!g_context) {
            ImGuiMCP::TextDisabled("Companions Path context is not initialized.");
            return;
        }

        Controller& controller = g_context->controller;
        const Model& model = controller.state();
        PendingAction action;

        if (model.followerIds.empty()) {
            if (ImGuiMCP::Button(Helper::MakeIdLabel(controller.text("ui.common.refresh"), "RefreshEmpty").c_str())) {
                action.type = PendingAction::Type::RefreshAll;
            }
            ImGuiMCP::SameLine();
            ImGuiMCP::TextDisabled("%s", controller.text("ui.followers.noneActive").c_str());
        } else {
            ImGuiMCP::PushStyleVar(ImGuiMCP::ImGuiStyleVar_CellPadding, ImGuiMCP::ImVec2(8.0f, 0.0f));
            if (ImGuiMCP::BeginTable("FollowersLayout", 2, ImGuiMCP::ImGuiTableFlags_BordersInnerV, ImGuiMCP::ImVec2(0.0f, -1.0f))) {
                ImGuiMCP::TableSetupColumn("Sidebar", ImGuiMCP::ImGuiTableColumnFlags_WidthFixed, 215.0f);
                ImGuiMCP::TableSetupColumn("Details", ImGuiMCP::ImGuiTableColumnFlags_WidthStretch);
                ImGuiMCP::TableNextRow();

                ImGuiMCP::TableSetColumnIndex(0);
                SidebarView::Render(controller, action);

                ImGuiMCP::TableSetColumnIndex(1);
                if (ImGuiMCP::BeginChild("Details", ImGuiMCP::ImVec2(0.0f, 0.0f), false)) {
                    FollowerView::Render(controller, action);
                }
                ImGuiMCP::EndChild();
                ImGuiMCP::EndTable();
            }
            ImGuiMCP::PopStyleVar();
        }

        controller.apply(action);
    }

    inline void __stdcall RenderGlobalSettingsMenu()
    {
        if (!g_context) {
            ImGuiMCP::TextDisabled("Companions Path context is not initialized.");
            return;
        }

        PendingAction action;
        const auto profiles = g_context->actorProfileRepository.getProfilesName();
        GlobalSettingsView::Render(g_context->controller, profiles, action);
        g_context->controller.apply(action);
    }

    inline void Register()
    {
        if (!SKSEMenuFramework::IsInstalled()) {
            return;
        }
        SKSEMenuFramework::SetSection("Companions' Path");
        SKSEMenuFramework::AddSectionItem("Followers", RenderFollowersMenu);
        SKSEMenuFramework::AddSectionItem("Options", RenderGlobalSettingsMenu);
    }
}
