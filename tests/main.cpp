#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "configuration/ConfigService.hpp"
#include "configuration/adapters/JsonConfigRepository.hpp"
#include "domain/ActorFactory.hpp"
#include "profiles/adapters/JsonProfileRepository.hpp"

using namespace CompanionsPath;

void TestConfigLoadAndSave()
{
    const auto uniqueId = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path() /
                          ("companions-path-config-test-" + std::to_string(uniqueId));
    std::filesystem::create_directories(directory);

    const auto configPath = directory / "config.json";
    JsonConfigRepository repository(configPath);
    Config config;
    ConfigService service({ config, repository });

    service.load();
    assert(config.profileName == "default");

    config.profileName = "delkouz";
    service.save(config);

    const Config loaded = repository.load();
    assert(loaded.profileName == "delkouz");
    assert(loaded.language == "english");

    std::filesystem::remove(configPath);
    std::filesystem::remove(directory);
}

void TestConfiguredGroupsStayInTheirPools()
{
    const ActorProfile defaults;
    assert(defaults.stats.empty());
    assert(defaults.perks.empty());
    assert(defaults.abilities.empty());

    const Profile profile = nlohmann::json::parse(R"({
        "base": {
            "stats": {
                "offense": {
                    "items": { "ActorValue:OneHanded": {} }
                },
                "social": {
                    "items": { "ActorValue:Speechcraft": {} }
                }
            },
            "perks": {
                "offense": {
                    "items": [ "PerkTree:OneHanded" ]
                },
                "social": {
                    "items": [ "PerkTree:Speechcraft" ]
                }
            },
            "abilities": {
                "custom": {
                    "items": [ "Skyrim.esm|0x000123" ]
                }
            }
        }
    })").get<Profile>();

    const Actor actor = ActorFactory::create("test", profile.resolve(ActorProfileQuery{}));
    assert(actor.stats.at("ActorValue:OneHanded").poolId == "offense");
    assert(actor.stats.at("ActorValue:Speechcraft").poolId == "social");
    assert(actor.perkTrees.at("PerkTree:OneHanded").poolId == "offense");
    assert(actor.perkTrees.at("PerkTree:Speechcraft").poolId == "social");
    assert(actor.abilityGroups.size() == 1);
    assert(actor.abilityGroups.contains("custom"));
}

void TestProfileSaveOnlyUpdatesBase()
{
    const auto uniqueId = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto directory = std::filesystem::temp_directory_path() /
                          ("companions-path-profile-test-" + std::to_string(uniqueId));
    std::filesystem::create_directories(directory);

    const auto profilePath = directory / "test.json";
    {
        std::ofstream profileFile(profilePath);
        profileFile << R"({
            "base": {
                "levelMultiplier": 1.0,
                "stats": {
                    "attributes": {
                        "pointsPerLevel": 1.0,
                        "items": { "ActorValue:Health": { "baseValue": 10 } }
                    }
                },
                "perks": {
                    "main": {
                        "pointsPerLevel": 1.0,
                        "items": [ "PerkTree:OneHanded" ]
                    }
                }
            },
            "overrides": {
                "tag:test": {
                    "stats": {
                        "attributes": {
                            "items": { "ActorValue:Health": { "baseValue": 20 } }
                        }
                    },
                    "perks": {
                        "main": {
                            "items": [ "PerkTree:Alchemy" ]
                        }
                    }
                }
            }
        })";
    }

    nlohmann::json originalProfile;
    {
        std::ifstream profileFile(profilePath);
        originalProfile = nlohmann::json::parse(profileFile);
    }

    JsonProfileRepository repository(directory);
    std::vector<std::string> profileErrors;
    repository.setErrorLogger([&profileErrors](const std::string& message) {
        profileErrors.push_back(message);
    });
    const Profile loadedProfile = repository.load("test");
    assert(loadedProfile.base.stats.at("attributes").items.at("ActorValue:Health").baseValue == 10.0f);
    assert(loadedProfile.base.perks.at("main").items == std::vector<PerkTreeId>{ "PerkTree:OneHanded" });
    assert(loadedProfile.overrides.at("tag:test").stats.at("attributes").items.at("ActorValue:Health").baseValue == 20.0f);
    assert(loadedProfile.overrides.at("tag:test").perks.at("main").items == std::vector<PerkTreeId>{ "PerkTree:Alchemy" });

    ActorProfilePatch baseProfile = repository.loadBaseActorProfile("test");
    baseProfile.levelMultiplier = 1.5f;
    baseProfile.stats["attributes"].pointsPerLevel = 1.4f;
    baseProfile.stats["attributes"].items["ActorValue:Health"].valuePerPoint = 1.1f;
    repository.saveBaseActorProfile("test", baseProfile);

    std::ifstream savedProfileFile(profilePath);
    const nlohmann::json savedProfile = nlohmann::json::parse(savedProfileFile);
    assert(savedProfile["base"]["levelMultiplier"].get<float>() == 1.5f);
    assert(savedProfile["base"]["stats"]["attributes"]["pointsPerLevel"].get<double>() == 1.4);
    assert(savedProfile["base"]["stats"]["attributes"]["items"]["ActorValue:Health"]["valuePerPoint"].get<double>() == 1.1);
    assert(savedProfile.dump().find("1.399999") == std::string::npos);
    assert(!savedProfile["base"].contains("baseValues"));
    assert(!savedProfile["base"]["stats"]["attributes"].contains("remove"));
    assert(savedProfile["base"]["perks"]["main"]["items"].is_array());
    assert(savedProfile["overrides"] == originalProfile["overrides"]);

    savedProfileFile.close();
    std::filesystem::remove(profilePath);

    const auto invalidProfilePath = directory / "invalid.json";
    {
        std::ofstream invalidProfileFile(invalidProfilePath);
        invalidProfileFile << R"({
            "base": {
                "perks": {
                    "main": {
                        "items": { "PerkTree:Alchemy": {} }
                    }
                }
            }
        })";
    }

    const Profile invalidProfile = repository.load("invalid");
    const ActorProfile defaults = invalidProfile.resolve(ActorProfileQuery{});
    assert(defaults.stats.empty());
    assert(defaults.perks.empty());
    assert(defaults.abilities.empty());
    assert(defaults.levelMultiplier == 1.0f);
    assert(profileErrors.size() == 1);
    assert(profileErrors.front().find("invalid profile 'invalid'") != std::string::npos);

    std::filesystem::remove(invalidProfilePath);
    std::filesystem::remove(directory);
}

int main()
{
    TestConfigLoadAndSave();
    TestConfiguredGroupsStayInTheirPools();
    TestProfileSaveOnlyUpdatesBase();

    Actor actor{ .actorLevel = 10, .playerLevel = 20 };

    ActorFactory::applySettings(actor, ActorSettings{
        .syncLevelWithPlayer = true,
        .levelMultiplier = 1.5f,
        .minLevel = 1,
        .maxLevel = 25
    });
    assert(actor.getVirtualLevel() == 25);

    ActorFactory::applySettings(actor, ActorSettings{
        .syncLevelWithPlayer = false,
        .levelMultiplier = 0.5f,
        .minLevel = 8,
        .maxLevel = -1
    });
    assert(actor.getVirtualLevel() == 8);

    std::cout << "Tous les tests sont passes avec succes !\n";
    return 0;
}