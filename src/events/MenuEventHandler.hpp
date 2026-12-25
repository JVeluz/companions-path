#pragma once

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <RE/B/BSTEvent.h>

#include "Context.hpp"

namespace CompanionsPath
{
    class MenuEventHandler : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
    {
    public:
        static void Register()
        {
            if (auto* ui = RE::UI::GetSingleton()) {
                static MenuEventHandler instance;
                ui->AddEventSink(&instance);
                SKSE::log::info("MenuEventHandler enregistré avec succès.");
            } else {
                SKSE::log::error("Impossible d'enregistrer MenuEventHandler : RE::UI est null.");
            }
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
        {
            if (!event || !g_context) {
                return RE::BSEventNotifyControl::kContinue;
            }

            if (!event->opening) {
                g_context->controller.refreshFollowers();
            }

            return RE::BSEventNotifyControl::kContinue;
        }
    };
}