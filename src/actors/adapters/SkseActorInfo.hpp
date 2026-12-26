#pragma once

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

#include <RE/Skyrim.h>

#include "types.hpp"
#include "infrastructure/SkseFormResolver.hpp"
#include "../ports/SkyrimActor.hpp"

namespace CompanionsPath
{
    class SkseActorInfo final : public SkyrimActorInfo
    {
    public:
        std::string getName(const ActorId& actorId) const override
        {
            if (auto* actor = SkseFormResolver::resolveActor(actorId)) {
                return actor->GetName();
            }
            return "";
        }

        std::string getRace(const ActorId& actorId) const override
        {
            if (auto* actor = SkseFormResolver::resolveActor(actorId)) {
                if (auto* race = actor->GetRace()) {
                    const char* editorId = race->GetFormEditorID();
                    return (editorId && editorId[0] != '\0') ? editorId : race->GetName();
                }
            }
            return "";
        }

        std::vector<std::string> getTags(const ActorId& actorId) const override
        {
            std::vector<std::string> tags;
            auto* actor = SkseFormResolver::resolveActor(actorId);
            if (!actor) {
                return tags;
            }

            std::unordered_set<std::string> seenKeywords;
            auto collectFromKeywordForm = [&](const RE::BGSKeywordForm* keywordForm) {
                if (!keywordForm || !keywordForm->keywords) {
                    return;
                }
                for (std::uint32_t index = 0; index < keywordForm->numKeywords; ++index) {
                    if (auto* keyword = keywordForm->keywords[index]) {
                        const char* editorId = keyword->GetFormEditorID();
                        if (editorId && editorId[0] != '\0' && seenKeywords.insert(editorId).second) {
                            tags.emplace_back(editorId);
                        }
                    }
                }
            };

            collectFromKeywordForm(actor->GetActorBase());
            collectFromKeywordForm(actor->GetRace());

            return tags;
        }

        int getLevel(const ActorId& actorId) const override
        {
            if (auto* actor = SkseFormResolver::resolveActor(actorId)) {
                return static_cast<int>(actor->GetLevel());
            }
            return 1;
        }
    };
}