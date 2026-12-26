#pragma once

#include <array>
#include <map>
#include <string_view>
#include <utility>

#include <RE/Skyrim.h>

#include "types.hpp"
#include "infrastructure/SkseFormResolver.hpp"
#include "../ports/SkyrimActor.hpp"

namespace CompanionsPath
{
    class SkseActorStats final : public SkyrimActorStats
    {
    private:
        static bool _isValidActorValue(RE::ActorValue actorValue)
        {
            return actorValue > RE::ActorValue::kNone && actorValue < RE::ActorValue::kTotal;
        }

        static float _readActorBaseValue(RE::Actor* actor, RE::ActorValue actorValue)
        {
            if (!actor || !_isValidActorValue(actorValue)) {
                return 0.0f;
            }

            if (const auto* npcBase = actor->GetActorBase()) {
                return npcBase->GetActorValue(actorValue);
            }

            if (const auto* actorOwner = actor->AsActorValueOwner()) {
                return actorOwner->GetBaseActorValue(actorValue);
            }

            return 0.0f;
        }

    public:
        float getBaseValue(const ActorId& actorId, StatId statId) const override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            const RE::ActorValue actorValue = SkseFormResolver::resolveActorValue(statId);
            return _readActorBaseValue(actor, actorValue);
        }

        std::map<StatId, float> getBaseValues(const ActorId& actorId) const override
        {
            std::map<StatId, float> values;
            auto* actor = SkseFormResolver::resolveActor(actorId);
            if (!actor) {
                return values;
            }

            static constexpr std::array<std::pair<std::string_view, RE::ActorValue>, 21> kTrackedStats{{
                { "ActorValue:Health",      RE::ActorValue::kHealth },
                { "ActorValue:Magicka",     RE::ActorValue::kMagicka },
                { "ActorValue:Stamina",     RE::ActorValue::kStamina },
                { "ActorValue:OneHanded",   RE::ActorValue::kOneHanded },
                { "ActorValue:TwoHanded",   RE::ActorValue::kTwoHanded },
                { "ActorValue:Marksman",    RE::ActorValue::kArchery },
                { "ActorValue:Block",       RE::ActorValue::kBlock },
                { "ActorValue:Smithing",    RE::ActorValue::kSmithing },
                { "ActorValue:HeavyArmor",  RE::ActorValue::kHeavyArmor },
                { "ActorValue:LightArmor",  RE::ActorValue::kLightArmor },
                { "ActorValue:Pickpocket",  RE::ActorValue::kPickpocket },
                { "ActorValue:Lockpicking", RE::ActorValue::kLockpicking },
                { "ActorValue:Sneak",       RE::ActorValue::kSneak },
                { "ActorValue:Alchemy",     RE::ActorValue::kAlchemy },
                { "ActorValue:Speechcraft", RE::ActorValue::kSpeech },
                { "ActorValue:Alteration",  RE::ActorValue::kAlteration },
                { "ActorValue:Conjuration", RE::ActorValue::kConjuration },
                { "ActorValue:Destruction", RE::ActorValue::kDestruction },
                { "ActorValue:Illusion",    RE::ActorValue::kIllusion },
                { "ActorValue:Restoration", RE::ActorValue::kRestoration },
                { "ActorValue:Enchanting",  RE::ActorValue::kEnchanting }
            }};

            for (const auto& [statId, actorValue] : kTrackedStats) {
                values.emplace(StatId(statId), _readActorBaseValue(actor, actorValue));
            }

            return values;
        }

        void setBaseValue(const ActorId& actorId, StatId statId, float value) override
        {
            auto* actor = SkseFormResolver::resolveActor(actorId);
            if (!actor) {
                return;
            }

            const RE::ActorValue actorValue = SkseFormResolver::resolveActorValue(statId);
            if (!_isValidActorValue(actorValue)) {
                return;
            }

            if (auto* actorOwner = actor->AsActorValueOwner()) {
                actorOwner->SetBaseActorValue(actorValue, value);
            }
        }
    };
}