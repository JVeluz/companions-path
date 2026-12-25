# Companions' Path

## What it does

Replaces auto-leveling for your followers with a custom in-game UI, giving you total control over their stats, perks, and abilities. Whenever your companions level up, you can manually distribute points into configurable stat pools (Attributes, Skills, Regeneration Rates, etc.), unlock perks, and toggle configured abilities to build them exactly how you want.

*(Personal note: This is my very first Skyrim mod! I wanted more granular control over companion stats, so I decided to learn how to make an SKSE plugin. Feedback is highly appreciated!)*

## Key features

- **Total Stat Control:** Allocate points across configurable stat pools such as Attributes, Skills, or Regeneration Rates. Customize base values, gain per point, and caps directly in JSON profiles.
- **Virtual Level System (Safe for Saves):** To keep your save files completely clean, the mod uses a "Virtual Level" system. Progression and individual actor settings are stored in the SKSE cosave without permanently altering base game records.
- **Companion Perk Trees:** Followers get access to fully functional perk trees grouped into customizable perk pools! Point allocation dynamically respects requirement trees and skill thresholds.
- **Configurable Abilities:** Enable or disable configured abilities per follower, with hover descriptions and optional limits on simultaneously active abilities.
- **Dynamic Perk Mod Support:** Fully compatible out-of-the-box with popular perk overhauls like **Ordinator**, **Vokrii**, **Adamant**, and more!
- **Custom Multipliers & Balancing:** Adjust `pointsPerLevel` for each stat and perk pool, as well as level sync, multipliers, and min/max level caps.
- **Profile-Based Config System:** Profiles are organized in JSON files using a `base` and `overrides` system, allowing you to tweak starting stats, racial bonuses, keyword templates, or actor-specific overrides easily.
- **Full Localization:** Automatic language detection based on Skyrim's language setting (English and French included by default) with easy custom JSON translation support.

## Installation and getting started

1. Ensure you have all the hard requirements installed (**SKSE64**, **Address Library**, and [SKSE Menu Framework](https://github.com/ersh1/SKSEMenuFramework)).
2. Install via your preferred Mod Manager (Vortex, MO2).
3. Load up your game, recruit a follower, and open the SKSE Menu Framework interface (default: **F1**) to access Companions' Path!

## Perk Overhauls & Compatibility

The plugin dynamically reads existing perk trees when the game loads.

- **Supported Perk Mods:** Any mod that modifies or adds perks to the standard perk trees (e.g., *Ordinator, Vokrii, Adamant*) works automatically out-of-the-box!
- **Potential Exceptions:** Mods that add completely brand-new custom perk trees from scratch outside the standard skill trees may require dedicated patches.
- **Follower Frameworks:** Lightweight frameworks like [Simple Follower Framework](https://www.nexusmods.com/skyrimspecialedition/mods/174017) work best. Heavy frameworks (NFF, AFT) that aggressively overwrite NPC stats may cause conflicts.

## File Structure

Inside the plugin folder:

```text
Data/SKSE/Plugins/CompanionsPath/
├── config.json
├── languages/
│   ├── english.json
│   └── french.json
└── profiles/
    ├── default.json
    └── vanilla.json
```

The profile name corresponds to its filename without `.json`. For example, `profiles/vanilla.json` appears as the `vanilla` profile in the UI. You can create a new profile by adding a JSON file in `profiles/`; it will be listed automatically when opening the Options menu.

## Configuration & Profiles

### Main Config (`config.json`)

```json
{
    "Language": "english",
    "Profile": "default"
}
```

The active profile selected in the UI is saved here and loaded at startup. The in-game language is determined by Skyrim's language setting, and the matching JSON file in `languages/` is loaded on demand.

### Profiles (`profiles/*.json`)

A profile is a JSON object with two main sections:
- `base`: Common settings applied to all actors.
- `overrides`: Additional patches applied only to actors matching a selector.

*(Note: Changes made in the in-game Options menu are saved to the `base` section of the selected profile and do not overwrite its `overrides`.)*

```json
{
    "base": {
        "syncLevelWithPlayer": true,
        "levelMultiplier": 1.0,
        "minLevel": 1,
        "maxLevel": -1,
        "stats": {
            "attributes": {
                "pointsPerLevel": 1.0,
                "items": {
                    "ActorValue:Health": {
                        "valuePerPoint": 10.0,
                        "baseValue": 100.0
                    },
                    "ActorValue:Magicka": {
                        "valuePerPoint": 10.0
                    }
                }
            },
            "rates": {
                "pointsPerLevel": 0.2,
                "items": {
                    "ActorValue:HealthRate": {
                        "baseValue": 0.7,
                        "valuePerPoint": 0.1
                    }
                }
            }
        },
        "perks": {
            "combat": {
                "pointsPerLevel": 1.0,
                "items": [
                    "PerkTree:OneHanded",
                    "PerkTree:Marksman"
                ]
            }
        },
        "abilities": {
            "meditations": {
                "maxActive": 1,
                "items": [
                    "Skyrim.esm|0x0E8281",
                    "Skyrim.esm|0x0E8282"
                ]
            }
        }
    },
    "overrides": {
        "race:ArgonianRace": {
            "stats": {
                "attributes": {
                    "items": {
                        "ActorValue:Health": {
                            "baseValue": 110.0
                        }
                    }
                }
            }
        },
        "tag:ActorTypeCreature": {
            "syncLevelWithPlayer": false,
            "levelMultiplier": 0.75
        }
    }
}
```

#### Core Settings

| Key | Description |
| --- | --- |
| `syncLevelWithPlayer` | If `true`, the virtual level scales alongside the player level. |
| `levelMultiplier` | Multiplier applied to the actor's level when sync is disabled. |
| `minLevel` | Minimum level (minimum allowed value is `1`). |
| `maxLevel` | Maximum level (`-1` means no cap). |
| `reset` | If `true` in a patch, resets the domain to default values before applying the patch. Use with caution. |

You can omit any field you do not wish to modify. In a patch, only the specified fields replace or extend previously applied values.

#### Stat Pools (`stats`)
Each top-level key under `stats` is a custom pool ID (e.g., `attributes`, `skills`, `rates`).
- `pointsPerLevel`: Points earned per level for this pool.
- `items`: Contains the ActorValues in the format `ActorValue:Name` (e.g., `ActorValue:Health`, `ActorValue:OneHanded`).
- For each ActorValue, you can define `baseValue`, `valuePerPoint`, and `maxValue` (`-1` means no cap). Avoid placing the same ActorValue in multiple pools.

#### Perk Pools (`perks`)
Each pool under `perks` contains `pointsPerLevel` and an `items` array of perk tree IDs (e.g., `PerkTree:OneHanded`). Trees and perks are built dynamically from game data.

#### Ability Groups (`abilities`)
Each group under `abilities` contains:
- `items`: List of ability forms in the format `Plugin.esm|0xFormID` (hexadecimal).
- `maxActive`: Maximum number of simultaneously active abilities (`-1` means no limit).

#### Advanced Overrides (`overrides`)
Override keys can target:
- `race:EditorID` — Race EditorID (e.g., `race:ArgonianRace`).
- `tag:EditorID` — Keyword carried by the actor or their race (e.g., `tag:ActorTypeCreature`).
- `actor:Identifier` — Specific actor using `Plugin.esm|0xFormID`, a full FormID, or an EditorID.

You can combine conditions with `+` (all must match), e.g., `race:ArgonianRace+tag:ActorTypeCreature`. Overrides are applied in order of specificity: `tag`, then `race`, then `actor`.

### Provided Example Profiles
- `default.json`: Customizable progression profile.
- `vanilla.json`: Profile aiming for progression closer to the base game.
- `delkouz.json`: My own profile testing a different progression.

*(Installed profiles may vary by version; the JSON files are the source of truth for exact values.)*

## Localization & Language Files

Language files are JSON objects of `"key": "text"` pairs loaded from `languages/<game-language>.json` based on Skyrim's `sLanguage:General` setting (cached for the session). Missing keys are displayed as-is without falling back to `english.json`.

Example:
```json
{
    "ui.tab.stats": "Stats",
    "ui.globalSettings.pointsPerLevel": "Points per level",
    "statGroup.attributes.name": "Attributes",
    "perkGroup.combat.name": "Combat",
    "abilityGroup.meditations.name": "Meditations",
    "actorValue.HealthRate.name": "Health Regeneration",
    "actorValue.HealthRate.description": "Rate at which Health regenerates."
}
```

- `ui.*`: Interface text.
- `statGroup.<id>.name`, `perkGroup.<id>.name`, `abilityGroup.<id>.name`: Names of your configured pools/groups (must match profile IDs).
- `actorValue.<Name>.name` & `actorValue.<Name>.description`: Custom ActorValue translations (useful for regeneration rates without in-game descriptions).

## Known UI Quirks & Display Notes

Due to how Skyrim handles NPC data display in external UI mods, you may notice a few cosmetic quirks:

- **Level Display Discrepancies in External UIs:** External UI mods (like [Skyrim Party Sheet](https://www.nexusmods.com/skyrimspecialedition/mods/167538)) read the NPC's static base record, showing their original level (e.g., Level 30). Companions' Path displays their Virtual Level (e.g., Level 50), which is what is actively used to calculate their combat attributes and perk points. Combat stats are fully applied regardless of what external menus display.
- **Perk Damage Increases:** Damage increases from assigned perks are applied in combat, but standard UI summaries may not reflect passive perk calculations. You can use mods like *Floating Damage* to see active combat numbers in real time.
- **Armor Rating Recalculation:** If armor perks or stats don't immediately update in external inspection menus, simply force your follower to unequip and re-equip an item to trigger a stats refresh.

## Recommended Mods

- [Simple Follower Framework](https://www.nexusmods.com/skyrimspecialedition/mods/174017): Clean, lightweight multi-follower support.
- [Follower Equip Control](https://www.nexusmods.com/skyrimspecialedition/mods/175124): Gear management and spell teaching.
- [Skyrim Party Sheet](https://www.nexusmods.com/skyrimspecialedition/mods/167538): Party stats overview at a glance.

## Credits

- A massive thank you to **TrumanAE** for [A Fun Way To Level Followers](https://www.nexusmods.com/skyrimspecialedition/mods/181813), which inspired this project.
- [libxse/commonlibsse-ng-template](https://github.com/libxse/commonlibsse-ng-template-NG) used as the foundation for this project.
- [CommonLibSSE-NG](https://github.com/CharmedBaryon/CommonLibSSE-NG) for the C++ interfaces for Skyrim and SKSE.
- [SKSE Menu Framework](https://github.com/ersh1/SKSEMenuFramework) for in-game menu integration, powered by [Dear ImGui](https://github.com/ocornut/imgui).
- [nlohmann/json](https://github.com/nlohmann/json) for JSON parsing and serialization.
- [XMake](https://xmake.io) for the build system and testing setup.
- The **SKSE team** and the **ImGui community**.

Source code available on GitHub: [Companions' Path](https://github.com/JVeluz/companions-path)