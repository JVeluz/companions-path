#pragma once

#include <algorithm>
#include <format>
#include <map>
#include <unordered_set>
#include <vector>

#include <RE/Skyrim.h>

#include "types.hpp"
#include "infrastructure/SkseFormResolver.hpp"
#include "../ports/SkyrimActor.hpp"

namespace CompanionsPath
{
    class SkseActorPerks final : public SkyrimActorPerks
    {
    private:
        static PerkId _formatPerkId(const RE::TESForm* form)
        {
            if (!form) {
                return {};
            }

            const auto* file = form->GetFile(0);
            if (!file) {
                return std::format("Dynamic|0x{:08X}", form->GetFormID());
            }

            return std::format("{}|0x{:06X}", file->GetFilename(), form->GetLocalFormID());
        }

        static std::vector<RE::BGSPerk*> _collectPerkChain(RE::BGSPerk* rootPerk)
        {
            std::vector<RE::BGSPerk*> chain;
            std::unordered_set<RE::FormID> visited;

            for (auto* current = rootPerk; current != nullptr; current = current->nextPerk) {
                if (!visited.insert(current->GetFormID()).second) {
                    break;
                }
                chain.push_back(current);
            }

            return chain;
        }

        static int _getChainRankForActor(RE::Actor* actor, const std::vector<RE::BGSPerk*>& chain)
        {
            int highestRank = 0;
            for (std::size_t i = 0; i < chain.size(); ++i) {
                if (actor->HasPerk(chain[i])) {
                    highestRank = static_cast<int>(i + 1);
                }
            }
            return highestRank;
        }

    public:
        bool hasPerk(const ActorId& actorId, const PerkId& perkId) const override
        {
            return getPerkRank(actorId, perkId) > 0;
        }

        int getPerkRank(const ActorId& actorId, const PerkId& perkId) const override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            auto* rootPerk = SkseFormResolver::resolvePerk(perkId);
            if (!actor || !rootPerk) {
                return 0;
            }

            const auto chain = _collectPerkChain(rootPerk);
            return _getChainRankForActor(actor, chain);
        }

        void setPerkRank(const ActorId& actorId, const PerkId& perkId, int targetRank) override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            auto* rootPerk = SkseFormResolver::resolvePerk(perkId);
            if (!actor || !rootPerk) {
                return;
            }

            const auto chain = _collectPerkChain(rootPerk);
            const int clampedTarget = std::clamp(targetRank, 0, static_cast<int>(chain.size()));

            for (int i = 0; i < static_cast<int>(chain.size()); ++i) {
                RE::BGSPerk* rankPerk = chain[i];
                const bool shouldHave = (i < clampedTarget);
                const bool currentlyHas = actor->HasPerk(rankPerk);

                if (shouldHave && !currentlyHas) {
                    actor->AddPerk(rankPerk);
                } else if (!shouldHave && currentlyHas) {
                    actor->RemovePerk(rankPerk);
                }
            }
        }

        std::map<PerkId, int> getBasePerkValues(const ActorId& actorId) const override
        {
            std::map<PerkId, int> basePerks;
            auto* actor = SkseFormResolver::resolveActor(actorId);
            if (!actor) {
                return basePerks;
            }

            const auto* npcBase = actor->GetActorBase();
            if (!npcBase || !npcBase->perks) {
                return basePerks;
            }

            std::unordered_set<RE::FormID> npcPerkIds;
            for (std::uint32_t i = 0; i < npcBase->perkCount; ++i) {
                if (const auto* perk = npcBase->perks[i].perk) {
                    npcPerkIds.insert(perk->GetFormID());
                }
            }

            std::unordered_set<RE::FormID> nonRootPerks;
            if (auto* dataHandler = RE::TESDataHandler::GetSingleton()) {
                for (auto* perk : dataHandler->GetFormArray<RE::BGSPerk>()) {
                    if (perk && perk->nextPerk) {
                        nonRootPerks.insert(perk->nextPerk->GetFormID());
                    }
                }
            }

            for (std::uint32_t i = 0; i < npcBase->perkCount; ++i) {
                auto* perk = npcBase->perks[i].perk;
                if (!perk || nonRootPerks.contains(perk->GetFormID())) {
                    continue;
                }

                const auto chain = _collectPerkChain(perk);
                int baseRank = 0;
                for (std::size_t r = 0; r < chain.size(); ++r) {
                    if (npcPerkIds.contains(chain[r]->GetFormID())) {
                        baseRank = static_cast<int>(r + 1);
                    }
                }

                if (baseRank > 0) {
                    basePerks.emplace(_formatPerkId(perk), baseRank);
                }
            }

            return basePerks;
        }

        void addPerk(const ActorId& actorId, const PerkId& perkId) override
        {
            if (!hasPerk(actorId, perkId)) {
                setPerkRank(actorId, perkId, 1);
            }
        }

        void removePerk(const ActorId& actorId, const PerkId& perkId) override
        {
            setPerkRank(actorId, perkId, 0);
        }
    };
}