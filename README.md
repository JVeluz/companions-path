# Companions' Path

## Technical Architecture

The plugin is written in C++23 and uses an architecture organized around the domain, services, adapters, and UI.

### Entry Point and Wiring

- `src/main.cpp` initializes SKSE, loads the configuration, detects the game language, and registers SKSE callbacks and menus.
- `src/Context.hpp` wires together repositories, services, Skyrim adapters, and the controller. It serves as the dependency composition root.

### Domain

- `src/domain/Actor.hpp`, `ActorProfile.hpp`, `Profile.hpp`, `ActorProgress.hpp`, and `ActorSettings.hpp` define the business data and rules.
- `src/domain/ActorFactory.hpp` builds the domain state of a companion from the profile, their saved progression, and the context provided by Skyrim.
- `src/domain/Profile.hpp` applies the `base` profile followed by matching overrides based on race, keywords, and actor identifier.
- `src/types.hpp` groups the type aliases used for identifiers.

### Services and Persistence

- `src/actors/ActorService.hpp` orchestrates changes to stats, perks, abilities, and individual settings.
- `src/profiles/ProfileService.hpp` loads the active profile and resolves its overrides; `src/profiles/adapters/JsonProfileRepository.hpp` reads and saves JSON profiles.
- `src/configuration/ConfigService.hpp` and `src/configuration/adapters/JsonConfigRepository.hpp` load and save `config.json`.
- `src/actors/adapters/CosaveProgressRepository.hpp` and `CosaveActorSettingsRepository.hpp` store progression and individual settings in the SKSE cosave.
- `src/languages/LanguageService.hpp` and `src/languages/adapters/JsonLanguageRepository.hpp` load JSON translations on demand and cache them.

### Skyrim and UI

- `src/skyrim/ports/SkyrimCatalog.hpp` defines access to game metadata; `src/skyrim/adapters/SkseSkyrimCatalog.hpp` retrieves ActorValues, perk trees/perks, and abilities from Skyrim/SKSE.
- `src/actors/adapters/` contains the SKSE adapters that read and modify in-game actors. `src/actors/adapters/SkseFormResolver.hpp` resolves form identifiers.
- `src/interfaces/Controller.hpp` connects the views to the services and prepares actions; `src/interfaces/views/` contains the Followers, Options, Stats, Perks, and Abilities views.
- `src/events/` contains the game and UI event handlers.

### Libraries

- [libxse/commonlibsse-ng-template](https://github.com/libxse/commonlibsse-ng-template-NG) provides the used as the foundation for this project.
- [CommonLibSSE-NG](https://github.com/CharmedBaryon/CommonLibSSE-NG) provides the C++ interfaces for Skyrim and SKSE; it is bundled in `lib/commonlibsse-ng`.
- [SKSE Menu Framework](https://github.com/ersh1/SKSEMenuFramework) provides menu integration; its copy is located in `lib/SKSEMenuFramework` and relies on [Dear ImGui](https://github.com/ocornut/imgui) for rendering.
- [nlohmann/json](https://github.com/nlohmann/json) reads and writes JSON files for configurations, profiles, and languages. The dependency is declared in `xmake.lua`.
- [XMake](https://xmake.io) drives compilation and testing; domain and repository test cases are in `tests/main.cpp`.

For player-facing JSON formats and usage examples, see [NEXUS.md](./NEXUS.md).

### Build
To build the project, run the following command:
```bat
xmake build
```

> ***Note:*** *This will generate a `build/windows/` directory in the **project's root directory** with the build output.*

### Build Output (Optional)
If you want to redirect the build output, set one of the following environment variables:

- Path to a Mod Manager mods folder: `XSE_TES5_MODS_PATH`

  or

- Path to a Skyrim install folder: `XSE_TES5_GAME_PATH`

**Alternatively**, use the [set_installdir](https://xmake.io/api/description/project-target.html#set-installdir) API to set a specific install path instead, either globally or per target. By default, your plugin `.dll` and `.pdb` are included, but you can *add* more files to be installed by using the [add_installfiles](https://xmake.io/api/description/project-target.html#add-installfiles) API.

### Project Generation (Optional)
If you use Visual Studio, run the following command:
```bat
xmake project -k vsxmake
```

> ***Note:*** *This will generate a `vsxmakeXXXX/` directory in the **project's root directory** using the latest version of Visual Studio installed on the system.*

**Alternatively**, if you do not use Visual Studio, you can generate a `compile_commands.json` file for use with a language server like clangd in any code editor that supports it, such as VS Code:
```bat
xmake project -k compile_commands
```

> ***Note:*** *You must have a language server extension installed to make use of this file. I recommend `clangd`. Do not have more than one installed at a time, as they will conflict with each other. I also recommend installing the `xmake` extension if available to make building the project easier.*

## Documentation
Please refer to the [Wiki](../../wiki/Home) for more advanced topics.