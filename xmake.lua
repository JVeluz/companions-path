-- include subprojects
includes("lib/commonlibsse-ng")

add_defines("NOMINMAX")

add_requires("nlohmann_json")

-- set project constants
set_project("companions-path")
set_version("0.0.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")

-- add common rules
add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

-- define targets
target("companions-path")
    add_rules("commonlibsse-ng.plugin", {
        name = "companions-path",
        author = "libxse",
        description = "SKSE64 plugin template using CommonLibSSE-NG"
    })

    add_packages("nlohmann_json")

    -- add src files
    add_files("src/**.cpp")
    -- add_headerfiles("src/**.h")
    add_headerfiles("src/**.hpp")
    add_includedirs("src", "lib/SKSEMenuFramework/resources", "lib/SKSEMenuFramework/imgui")
    -- set_pcxxheader("src/pch.h")

    after_build(function (target)
        local mod_dir = "J:/Mods/Skyrim Special Edition/Skyrim Special Edition 1.6.640 - Dev/mods/Companions Path Unstable/SKSE/Plugins"
        os.mkdir(mod_dir)
        os.cp(target:targetfile(), mod_dir)
        print("DLL copiée avec succès vers : " .. mod_dir)
    end)

target("tests")
    set_kind("binary")
    set_languages("c++23")
    add_includedirs("src", "lib/SKSEMenuFramework/resources", "lib/SKSEMenuFramework/imgui")
    add_files("tests/main.cpp")
    add_tests("default")
    add_packages("nlohmann_json")