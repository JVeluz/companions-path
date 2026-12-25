#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <memory>
#include <string>

#include "Context.hpp"
#include "actors/adapters/CosaveProgressRepository.hpp"
#include "actors/adapters/CosaveActorSettingsRepository.hpp"
#include "events/MenuEventHandler.hpp"
#include "interfaces/views/View.hpp"

namespace CompanionsPath
{
    namespace
    {
        void OnCosaveSave(SKSE::SerializationInterface* intfc)
        {
            CosaveProgressRepository::OnSave(intfc);
            CosaveActorSettingsRepository::OnSave(intfc);
        }

        void OnCosaveLoad(SKSE::SerializationInterface* intfc)
        {
            CosaveProgressRepository::BeginLoad();
            CosaveActorSettingsRepository::BeginLoad();

            std::uint32_t type = 0;
            std::uint32_t version = 0;
            std::uint32_t length = 0;
            while (intfc->GetNextRecordInfo(type, version, length)) {
                CosaveProgressRepository::LoadRecord(intfc, type, version);
                CosaveActorSettingsRepository::LoadRecord(intfc, type, version);
            }

            CosaveProgressRepository::EndLoad();
            CosaveActorSettingsRepository::EndLoad();
        }

        void OnCosaveRevert(SKSE::SerializationInterface* intfc)
        {
            CosaveProgressRepository::OnRevert(intfc);
            CosaveActorSettingsRepository::OnRevert(intfc);
        }

        void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
        {
            if (!a_msg) {
                return;
            }

            switch (a_msg->type) {
                case SKSE::MessagingInterface::kPostLoad:
                    View::Register();
                    break;

                case SKSE::MessagingInterface::kDataLoaded:
                    if (g_context) {
                        std::string gameLanguage = "english";
                        if (auto* settings = RE::INISettingCollection::GetSingleton()) {
                            if (auto* setting = settings->GetSetting("sLanguage:General")) {
                                const char* value = setting->GetString();
                                if (value && *value != '\0') {
                                    gameLanguage = value;
                                }
                            }
                        }
                        std::transform(
                            gameLanguage.begin(),
                            gameLanguage.end(),
                            gameLanguage.begin(),
                            [](unsigned char character) {
                                return static_cast<char>(std::tolower(character));
                            });
                        g_context->config.language = std::move(gameLanguage);
                        g_context->controller.loadCatalog();
                    }
                    MenuEventHandler::Register();
                    break;

                case SKSE::MessagingInterface::kPreLoadGame:
                    if (g_context) {
                        CosaveProgressRepository::BeginLoad();
                        CosaveActorSettingsRepository::BeginLoad();
                        g_context->actorService.invalidateCache();
                        g_context->controller.clearFollowers();
                    }
                    break;

                case SKSE::MessagingInterface::kPostLoadGame:
                    if (g_context) {
                        g_context->actorService.invalidateCache();
                        g_context->controller.refreshFollowers();
                    }
                    break;

                case SKSE::MessagingInterface::kNewGame:
                    if (g_context) {
                        CosaveProgressRepository::BeginLoad();
                        CosaveActorSettingsRepository::BeginLoad();
                        g_context->actorService.invalidateCache();
                        g_context->controller.refreshFollowers();
                    }
                    break;
            }
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    using namespace CompanionsPath;

    SKSE::Init(a_skse);
    SKSE::log::info("CompanionsPath chargé !");

    g_context = std::make_unique<Context>();
    g_context->configService.load();
    g_context->actorProfileRepository.setErrorLogger([](const std::string& message) {
        SKSE::log::error("{}", message);
    });

    if (const auto* serialization = SKSE::GetSerializationInterface()) {
        serialization->SetUniqueID(CosaveProgressRepository::kSerializationUniqueId);
        serialization->SetSaveCallback(OnCosaveSave);
        serialization->SetLoadCallback(OnCosaveLoad);
        serialization->SetRevertCallback(OnCosaveRevert);
    } else {
        SKSE::log::error("Impossible de récupérer l'interface de sérialisation SKSE.");
        return false;
    }

    if (const auto* messaging = SKSE::GetMessagingInterface()) {
        messaging->RegisterListener(OnSKSEMessage);
    } else {
        SKSE::log::error("Impossible de récupérer l'interface de messagerie SKSE.");
        return false;
    }

    return true;
}
