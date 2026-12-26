#pragma once

#include <cstdint>
#include <format>
#include <string>
#include <string_view>

#include <RE/Skyrim.h>

#include "types.hpp"

namespace CompanionsPath
{
    struct SkseFormResolver
    {
        static std::string makeFormId(const RE::TESForm* form)
        {
            if (!form) {
                return "";
            }

            const RE::FormID formId = form->GetFormID();
            const std::uint8_t modIndex = static_cast<std::uint8_t>(formId >> 24);

            if (modIndex == 0xFF) {
                return std::format("Dynamic|{:08X}", formId);
            }

            if (auto* dataHandler = RE::TESDataHandler::GetSingleton()) {
                if (modIndex == 0xFE) {
                    const std::uint16_t lightIndex = static_cast<std::uint16_t>((formId >> 12) & 0x0FFF);
                    if (const auto* file = dataHandler->LookupLoadedLightModByIndex(lightIndex)) {
                        return std::format("{}|{:03X}", file->GetFilename(), formId & 0x0FFF);
                    }
                } else {
                    if (const auto* file = dataHandler->LookupLoadedModByIndex(modIndex)) {
                        return std::format("{}|{:06X}", file->GetFilename(), formId & 0x00FFFFFF);
                    }
                }
            }

            // Fallback si introuvable dans le load order
            if (const auto* file = form->GetFile(0)) {
                return std::format("{}|{:06X}", file->GetFilename(), form->GetLocalFormID());
            }
            return std::format("Dynamic|{:08X}", formId);
        }

        static ActorId makeActorId(const RE::Actor* actor)
        {
            return makeFormId(actor);
        }

        static RE::TESForm* resolveForm(const std::string& identifier)
        {
            if (identifier.empty()) {
                return nullptr;
            }

            // Format "PluginName.esm|LocalFormID" ou "Dynamic|FullFormID"
            if (const auto separator = identifier.find('|'); separator != std::string::npos) {
                const std::string pluginName = identifier.substr(0, separator);
                const std::string formIdString = identifier.substr(separator + 1);

                try {
                    std::size_t parsedLength = 0;
                    const auto parsedId = static_cast<RE::FormID>(std::stoul(formIdString, &parsedLength, 16));
                    if (parsedLength == formIdString.size()) {
                        if (pluginName == "Dynamic") {
                            return RE::TESForm::LookupByID(parsedId);
                        }
                        if (auto* dataHandler = RE::TESDataHandler::GetSingleton()) {
                            if (auto* form = dataHandler->LookupForm(parsedId, pluginName)) {
                                return form;
                            }
                            if (pluginName == "Update.esm") {
                                return dataHandler->LookupForm(parsedId, "Skyrim.esm");
                            }
                        }
                    }
                } catch (const std::exception&) {
                    return nullptr;
                }
                return nullptr;
            }

            // Fallback : FormID complet en hexadécimal (ex: "0x0001A695")
            try {
                std::size_t parsedLength = 0;
                const auto formId = static_cast<RE::FormID>(std::stoul(identifier, &parsedLength, 16));
                if (parsedLength == identifier.size()) {
                    if (auto* form = RE::TESForm::LookupByID(formId)) {
                        return form;
                    }
                }
            } catch (const std::exception&) {
                // Pas un hexadécimal valide -> fallback sur EditorID
            }

            return RE::TESForm::LookupByEditorID(identifier);
        }

        static RE::Actor* resolveActor(const ActorId& actorId)
        {
            if (actorId == "player") {
                return RE::PlayerCharacter::GetSingleton();
            }

            auto* form = resolveForm(actorId);
            return form ? form->As<RE::Actor>() : nullptr;
        }

        static RE::ActorValue resolveActorValue(const StatId& statId)
        {
            constexpr std::string_view prefix = "ActorValue:";
            std::string_view rawName = statId;
            if (rawName.starts_with(prefix)) {
                rawName.remove_prefix(prefix.size());
            }

            if (auto* actorValueList = RE::ActorValueList::GetSingleton()) {
                const std::string nameString(rawName);
                return actorValueList->LookupActorValueByName(nameString.c_str());
            }
            return RE::ActorValue::kNone;
        }

        static RE::BGSPerk* resolvePerk(const PerkId& perkId)
        {
            constexpr std::string_view prefix = "Perk:";
            std::string_view rawId = perkId;
            if (rawId.starts_with(prefix)) {
                rawId.remove_prefix(prefix.size());
            }

            auto* form = resolveForm(std::string(rawId));
            return form ? form->As<RE::BGSPerk>() : nullptr;
        }

        static RE::TESForm* resolveAbilityForm(const AbilityId& abilityId)
        {
            constexpr std::string_view prefix = "Ability:";
            std::string_view rawId = abilityId;
            if (rawId.starts_with(prefix)) {
                rawId.remove_prefix(prefix.size());
            }

            return resolveForm(std::string(rawId));
        }
    };
}