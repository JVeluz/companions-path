#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <RE/Skyrim.h>
#include <SKSE/Translation.h>

#include "types.hpp"

#include "../ports/SkyrimCatalog.hpp"

#include "actors/adapters/SkseFormResolver.hpp"

namespace CompanionsPath
{
    class SkseSkyrimCatalog final : public SkyrimCatalog
    {
    private:
        static constexpr std::string_view kActorValuePrefix = "ActorValue:";
        static constexpr std::string_view kPerkTreePrefix = "PerkTree:";

        struct TreeCoordinates
        {
            float x = 0.0f;
            float y = 0.0f;
        };

        static PerkId _formatFormId(const RE::TESForm* form)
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

        static int _extractSinglePerkSkillLevel(RE::BGSPerk* perk, RE::ActorValue skillAv)
        {
            if (!perk || skillAv == RE::ActorValue::kNone) {
                return 0;
            }

            int requiredLevel = 0;
            for (auto* item = perk->perkConditions.head; item; item = item->next) {
                const auto& data = item->data;
                const auto func = data.functionData.function.get();
                if (func == RE::FUNCTION_DATA::FunctionID::kGetBaseActorValue ||
                    func == RE::FUNCTION_DATA::FunctionID::kGetActorValue ||
                    func == RE::FUNCTION_DATA::FunctionID::kGetPermanentActorValue) {
                    const auto paramAv = static_cast<RE::ActorValue>(reinterpret_cast<std::uintptr_t>(data.functionData.params[0]));
                    if (paramAv == skillAv) {
                        int val = static_cast<int>(data.comparisonValue.f);
                        if (data.flags.opCode == RE::CONDITION_ITEM_DATA::OpCode::kGreaterThan) {
                            val += 1;
                        }
                        requiredLevel = (std::max)(requiredLevel, val);
                    }
                }
            }

            return requiredLevel;
        }

        static std::vector<int> _extractRankRequirements(RE::BGSPerk* rootPerk, RE::ActorValue skillAv)
        {
            std::vector<int> requirements;
            std::unordered_set<const RE::BGSPerk*> visited;

            for (auto* current = rootPerk; current && !visited.contains(current); current = current->nextPerk) {
                visited.insert(current);
                requirements.push_back(_extractSinglePerkSkillLevel(current, skillAv));
            }

            if (requirements.empty()) {
                requirements.push_back(0);
            }

            return requirements;
        }

        static void _collectTreeNodePositions(
            RE::BGSSkillPerkTreeNode* node,
            std::unordered_map<RE::FormID, TreeCoordinates>& outPositions,
            std::unordered_map<const RE::BGSSkillPerkTreeNode*, bool>& visited,
            bool isRoot = true)
        {
            if (!node || visited[node]) {
                return;
            }
            visited[node] = true;

            if (node->perk) {
                const TreeCoordinates coords{
                    .x = static_cast<float>(node->perkGridX) + static_cast<float>(node->horizontalPosition),
                    .y = static_cast<float>(node->perkGridY) + static_cast<float>(node->verticalPosition)
                };

                if (isRoot) {
                    outPositions.try_emplace(node->perk->GetFormID(), coords);
                } else {
                    outPositions[node->perk->GetFormID()] = coords;
                }
            }

            for (auto* child : node->children) {
                _collectTreeNodePositions(child, outPositions, visited, false);
            }
        }

        static void _collectTreeNodes(
            RE::BGSSkillPerkTreeNode* node,
            std::vector<RE::BGSSkillPerkTreeNode*>& outNodes,
            std::unordered_set<const RE::BGSSkillPerkTreeNode*>& visited)
        {
            if (!node || visited.contains(node)) {
                return;
            }
            visited.insert(node);
            outNodes.push_back(node);

            for (auto* child : node->children) {
                _collectTreeNodes(child, outNodes, visited);
            }
        }

        static std::unordered_map<RE::FormID, TreeCoordinates> _buildPerkPositionMap()
        {
            std::unordered_map<RE::FormID, TreeCoordinates> positions;
            std::unordered_map<const RE::BGSSkillPerkTreeNode*, bool> visited;

            constexpr auto totalActorValues = std::to_underlying(RE::ActorValue::kTotal);
            for (std::size_t index = 0; index < totalActorValues; ++index) {
                const auto actorValue = static_cast<RE::ActorValue>(index);
                auto* avInfo = RE::ActorValueList::GetActorValueInfo(actorValue);
                if (avInfo && avInfo->perkTree) {
                    _collectTreeNodePositions(avInfo->perkTree, positions, visited);
                }
            }

            return positions;
        }

        static std::string _translateActorValueName(const char* enumName, const char* fallbackName)
        {
            std::vector<std::string> translationKeys;
            if (enumName && enumName[0] != '\0') {
                translationKeys.emplace_back(std::string("$") + enumName);
                if (std::string_view(enumName) == "Marksman") {
                    translationKeys.emplace_back("$Archery");
                } else if (std::string_view(enumName) == "Speechcraft") {
                    translationKeys.emplace_back("$Speech");
                }
            }
            if (fallbackName && fallbackName[0] != '\0') {
                translationKeys.emplace_back(std::string("$") + fallbackName);
            }

            for (const std::string& key : translationKeys) {
                std::string translatedName;
                if (SKSE::Translation::Translate(key, translatedName) && !translatedName.empty()) {
                    return translatedName;
                }
            }

            return fallbackName && fallbackName[0] != '\0' ? fallbackName : "";
        }

        static StatMetadata _buildStatMetadata(RE::ActorValueInfo* actorValueInfo, const StatId& fallbackId)
        {
            if (!actorValueInfo) {
                return StatMetadata{ .statId = fallbackId };
            }

            const char* enumName = actorValueInfo->enumName;
            const StatId statId = (enumName && enumName[0] != '\0')
                ? (std::string(kActorValuePrefix) + enumName)
                : fallbackId;

            const char* fullName = actorValueInfo->GetName();
            RE::BSString descriptionBuffer;
            actorValueInfo->GetDescription(descriptionBuffer, actorValueInfo);

            return StatMetadata{
                .statId = statId,
                .displayName = _translateActorValueName(enumName, fullName),
                .description = descriptionBuffer.c_str() ? descriptionBuffer.c_str() : ""
            };
        }

        static PerkMetadata _buildPerkMetadata(
            RE::BGSPerk* perk,
            const std::unordered_map<RE::FormID, TreeCoordinates>& positions)
        {
            const char* fullName = perk->GetName();
            RE::BSString descriptionBuffer;
            perk->GetDescription(descriptionBuffer, perk);

            TreeCoordinates coords{};
            if (auto it = positions.find(perk->GetFormID()); it != positions.end()) {
                coords = it->second;
            }

            return PerkMetadata{
                .perkId = _formatFormId(perk),
                .displayName = (fullName && fullName[0] != '\0') ? fullName : "",
                .description = descriptionBuffer.c_str() ? descriptionBuffer.c_str() : "",
                .horizontalPosition = coords.x,
                .verticalPosition = coords.y
            };
        }

    public:
        std::vector<StatMetadata> getAllStats() const override
        {
            constexpr auto totalActorValues = std::to_underlying(RE::ActorValue::kTotal);

            std::vector<StatMetadata> results;
            results.reserve(totalActorValues);

            for (std::size_t index = 0; index < totalActorValues; ++index) {
                const auto actorValue = static_cast<RE::ActorValue>(index);
                auto* actorValueInfo = RE::ActorValueList::GetActorValueInfo(actorValue);
                if (!actorValueInfo || !actorValueInfo->enumName || actorValueInfo->enumName[0] == '\0') {
                    continue;
                }

                const StatId statId = std::string(kActorValuePrefix) + actorValueInfo->enumName;
                results.emplace_back(_buildStatMetadata(actorValueInfo, statId));
            }

            return results;
        }

        std::vector<PerkMetadata> getAllPerks() const override
        {
            auto* dataHandler = RE::TESDataHandler::GetSingleton();
            if (!dataHandler) {
                return {};
            }

            const auto positions = _buildPerkPositionMap();
            const auto& perks = dataHandler->GetFormArray<RE::BGSPerk>();

            std::vector<PerkMetadata> results;
            results.reserve(perks.size());

            for (auto* perk : perks) {
                if (!perk) {
                    continue;
                }

                results.emplace_back(_buildPerkMetadata(perk, positions));
            }

            return results;
        }

        AbilityMetadata getAbility(const AbilityId& abilityId) const override
        {
            AbilityMetadata meta{ .abilityId = abilityId };
            auto* form = SkseFormResolver::resolveAbilityForm(abilityId);
            if (!form) {
                return meta;
            }

            const char* fullName = form->GetName();
            if (fullName && fullName[0] != '\0') {
                meta.displayName = fullName;
            }

            if (auto* spell = form->As<RE::SpellItem>()) {
                RE::BSString descBuffer;
                spell->GetDescription(descBuffer, nullptr);
                if (descBuffer.c_str() && descBuffer.c_str()[0] != '\0') {
                    meta.description = descBuffer.c_str();
                } else {
                    for (const auto* effect : spell->effects) {
                        if (effect && effect->baseEffect) {
                            const char* mgefDesc = effect->baseEffect->magicItemDescription.c_str();
                            if (mgefDesc && mgefDesc[0] != '\0') {
                                meta.description = mgefDesc;
                                break;
                            }
                        }
                    }
                }
            } else if (auto* perk = form->As<RE::BGSPerk>()) {
                RE::BSString descBuffer;
                perk->GetDescription(descBuffer, nullptr);
                if (descBuffer.c_str()) {
                    meta.description = descBuffer.c_str();
                }
            }

            return meta;
        }

        static ActorProfile::PerkTree _buildPerkTree(RE::ActorValue skillAv, RE::ActorValueInfo* avInfo)
        {
            ActorProfile::PerkTree result{};
            if (!avInfo || !avInfo->perkTree) {
                return result;
            }

            if (avInfo->enumName && avInfo->enumName[0] != '\0') {
                result.associatedSkill = std::string(kActorValuePrefix) + avInfo->enumName;
            }

            std::vector<RE::BGSSkillPerkTreeNode*> rawNodes;
            std::unordered_set<const RE::BGSSkillPerkTreeNode*> visited;
            _collectTreeNodes(avInfo->perkTree, rawNodes, visited);

            auto pushUnique = [](std::vector<PerkId>& list, const PerkId& id) {
                if (!id.empty() && std::ranges::find(list, id) == list.end()) {
                    list.push_back(id);
                }
            };

            for (auto* treeNode : rawNodes) {
                if (!treeNode || !treeNode->perk) {
                    continue;
                }

                const PerkId perkId = _formatFormId(treeNode->perk);
                if (perkId.empty()) {
                    continue;
                }

                auto rankReqs = _extractRankRequirements(treeNode->perk, skillAv);
                const int maxRanks = static_cast<int>(rankReqs.size());
                const int firstMinSkill = rankReqs.empty() ? 0 : rankReqs.front();

                auto [it, inserted] = result.perks.try_emplace(perkId, ActorProfile::Perk{
                    .maxValue = maxRanks,
                    .minSkillLevel = firstMinSkill,
                    .minSkillLevels = std::move(rankReqs)
                });

                for (auto* parentNode : treeNode->parents) {
                    if (parentNode && parentNode->perk) {
                        pushUnique(it->second.parents, _formatFormId(parentNode->perk));
                    }
                }

                for (auto* childNode : treeNode->children) {
                    if (childNode && childNode->perk) {
                        const PerkId childId = _formatFormId(childNode->perk);
                        pushUnique(it->second.children, childId);
                    }
                }
            }

            for (const auto& [parentId, perk] : result.perks) {
                for (const auto& childId : perk.children) {
                    if (auto childIt = result.perks.find(childId); childIt != result.perks.end()) {
                        pushUnique(childIt->second.parents, parentId);
                    }
                }
            }

            return result;
        }

        std::map<PerkTreeId, ActorProfile::PerkTree> getPerkTrees() const override
        {
            constexpr auto totalActorValues = std::to_underlying(RE::ActorValue::kTotal);

            std::map<PerkTreeId, ActorProfile::PerkTree> results;
            for (std::size_t index = 0; index < totalActorValues; ++index) {
                const auto skillAv = static_cast<RE::ActorValue>(index);
                auto* avInfo = RE::ActorValueList::GetActorValueInfo(skillAv);
                if (!avInfo || !avInfo->perkTree || !avInfo->enumName || avInfo->enumName[0] == '\0') {
                    continue;
                }

                const PerkTreeId treeId = std::string(kPerkTreePrefix) + avInfo->enumName;
                results.emplace(treeId, _buildPerkTree(skillAv, avInfo));
            }

            return results;
        }
    };
}