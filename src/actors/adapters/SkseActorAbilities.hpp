#pragma once

#include <RE/Skyrim.h>

#include "types.hpp"
#include "infrastructure/SkseFormResolver.hpp"
#include "../ports/SkyrimActor.hpp"


namespace CompanionsPath
{
    class SkseActorAbilities final : public SkyrimActorAbilities
    {
    public:
        bool hasAbility(const ActorId& actorId, const AbilityId& abilityId) override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            auto* form = SkseFormResolver::resolveAbilityForm(abilityId);
            if (!actor || !form) {
                return false;
            }

            if (auto* spell = form->As<RE::SpellItem>()) {
                return actor->HasSpell(spell);
            }
            if (auto* perk = form->As<RE::BGSPerk>()) {
                return actor->HasPerk(perk);
            }
            return false;
        }

        void addAbility(const ActorId& actorId, const AbilityId& abilityId) override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            auto* form = SkseFormResolver::resolveAbilityForm(abilityId);
            if (!actor || !form) {
                return;
            }

            if (auto* spell = form->As<RE::SpellItem>()) {
                if (!actor->HasSpell(spell)) {
                    actor->AddSpell(spell);
                }
            } else if (auto* perk = form->As<RE::BGSPerk>()) {
                if (!actor->HasPerk(perk)) {
                    actor->AddPerk(perk);
                }
            }
        }

        void removeAbility(const ActorId& actorId, const AbilityId& abilityId) override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            auto* form = SkseFormResolver::resolveAbilityForm(abilityId);
            if (!actor || !form) {
                return;
            }

            if (auto* spell = form->As<RE::SpellItem>()) {
                if (actor->HasSpell(spell)) {
                    actor->RemoveSpell(spell);
                }
            } else if (auto* perk = form->As<RE::BGSPerk>()) {
                if (actor->HasPerk(perk)) {
                    actor->RemovePerk(perk);
                }
            }
        }
    };
}