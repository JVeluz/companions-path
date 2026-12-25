// adapters/SkyrimFollower.hpp
#pragma once

#include <format>
#include <unordered_set>
#include <vector>

#include <RE/Skyrim.h>

#include "../ports/GameFollower.hpp"

namespace CompanionsPath
{
    class SkyrimFollower final : public GameFollower
    {
    public:
        std::vector<ActorId> getIds() const override
        {
            const auto followers = getActiveFollowers();
            std::vector<ActorId> ids;
            ids.reserve(followers.size());

            for (const auto* actor : followers) {
                ids.push_back(makeActorId(actor));
            }
            return ids;
        }

    private:
        static std::vector<RE::Actor*> getActiveFollowers()
        {
            std::vector<RE::Actor*> result;

            if (auto* ui = RE::UI::GetSingleton()) {
                if (ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME)) {
                    return result;
                }
            }

            auto* player = RE::PlayerCharacter::GetSingleton();
            if (!player || !player->GetParentCell() || !player->Is3DLoaded()) {
                return result;
            }

            auto* processLists = RE::ProcessLists::GetSingleton();
            if (!processLists) {
                return result;
            }

            std::unordered_set<RE::Actor*> seen;

            // Factions standards de compagnons / mercenaires (Skyrim.esm)
            auto* followerFaction = RE::TESForm::LookupByID<RE::TESFaction>(0x0005C84E); // CurrentFollowerFaction
            auto* hirelingFaction = RE::TESForm::LookupByID<RE::TESFaction>(0x000BD738); // CurrentHireling

            auto evaluateActor = [&](RE::Actor* actor) {
                if (!actor || actor->IsPlayerRef() || actor->IsDead() || actor->IsDisabled()) {
                    return;
                }
                if (seen.contains(actor)) {
                    return;
                }

                if (isFollowingPlayer(actor, followerFaction, hirelingFaction)) {
                    seen.insert(actor);
                    result.push_back(actor);
                }
            };

            // 1. Acteurs en haute priorité (autour du joueur)
            for (const auto& actorHandle : processLists->highActorHandles) {
                if (!actorHandle) {
                    continue;
                }
                if (auto actorPtr = actorHandle.get()) {
                    evaluateActor(actorPtr.get());
                }
            }

            // 2. Acteurs en priorité moyenne (compagnons distancés ou en transition de cellule)
            for (const auto& actorHandle : processLists->middleHighActorHandles) {
                if (!actorHandle) {
                    continue;
                }
                if (auto actorPtr = actorHandle.get()) {
                    evaluateActor(actorPtr.get());
                }
            }

            // 3. Monture actuelle du joueur
            const auto mountHandle = player->GetInfoRuntimeData().lastRiddenMount;
            if (mountHandle) {
                if (auto horsePtr = mountHandle.get()) {
                    RE::Actor* horse = horsePtr.get();
                    if (horse && !horse->IsDead() && !horse->IsDisabled() && !seen.contains(horse)) {
                        seen.insert(horse);
                        result.push_back(horse);
                    }
                }
            }

            return result;
        }

        static bool isFollowingPlayer(
            RE::Actor* actor,
            RE::TESFaction* followerFaction,
            RE::TESFaction* hirelingFaction)
        {
            // Exclure les invocations temporaires et créatures réanimées
            if (actor->IsSummoned()) {
                return false;
            }

            // A. Coéquipier actif (Vanilla + Simple Follower Framework / NFF / AFT / compagnons custom)
            if (actor->IsPlayerTeammate()) {
                return true;
            }

            // B. Membre actif des factions de compagnons (rang >= 0 uniquement ; -1 = ancien/inactif)
            if (followerFaction && actor->GetFactionRank(followerFaction, false) >= 0) {
                return true;
            }
            if (hirelingFaction && actor->GetFactionRank(hirelingFaction, false) >= 0) {
                return true;
            }

            return false;
        }

        static ActorId makeActorId(const RE::Actor* actor)
        {
            if (!actor) {
                return "";
            }

            if (const auto* file = actor->GetFile(0)) {
                return std::format("{}|{:06X}", file->GetFilename(), actor->GetLocalFormID());
            }
            return std::format("Dynamic|{:08X}", actor->GetFormID());
        }
    };
}