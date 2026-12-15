newoption {
    trigger = "cpp17",
    description = "Compile the game and checks as C++17 instead of C++20"
}

local raylib = "vendor/raylib/src"
local targetSystem = _OPTIONS["os"] or os.host()
if not os.isfile(raylib .. "/raylib.h") then
    error("Raylib source is missing. Run the setup script for your platform.")
end

workspace "AI-Snake"
    configurations { "Debug", "Release" }
    startproject "AI-Snake"
    system (targetSystem)
    location ("build/" .. targetSystem)
    targetdir "bin/%{cfg.system}/%{cfg.buildcfg}"
    objdir "build/obj/%{cfg.system}/%{cfg.buildcfg}/%{prj.name}"

    filter "system:windows"
        architecture "x86_64"
        systemversion "latest"

    filter "system:macosx"
        toolset "clang"

    filter "configurations:Debug"
        symbols "On"

    filter "configurations:Release"
        optimize "Speed"
        defines { "NDEBUG" }

    filter {}

project "LogicTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect (_OPTIONS["cpp17"] and "C++17" or "C++20")
    warnings "Extra"
    files {
        "tests/LogicTests.cpp", "src/Grid.cpp", "src/Snake.cpp", "src/Fruit.cpp", "src/Pathfinder.cpp",
        "src/AutoPilot.cpp", "src/DemoScenarios.cpp"
    }
    includedirs { "include" }

project "raylib"
    kind "StaticLib"
    language "C"
    cdialect "C99"
    includedirs { raylib .. "/external/glfw/include" }
    defines { "PLATFORM_DESKTOP_GLFW", "GRAPHICS_API_OPENGL_33" }
    files {
        raylib .. "/rcore.c", raylib .. "/rglfw.c", raylib .. "/rshapes.c",
        raylib .. "/rtextures.c", raylib .. "/rtext.c", raylib .. "/utils.c",
        raylib .. "/rmodels.c", raylib .. "/raudio.c"
    }

    filter "system:windows"
        defines { "_CRT_SECURE_NO_WARNINGS" }

    -- Raylib's GLFW amalgamation includes Cocoa Objective-C sources on macOS.
    filter { "system:macosx", "files:**/rglfw.c" }
        compileas "Objective-C"

    filter {}

project "AI-Snake"
    kind "ConsoleApp"
    language "C++"
    cppdialect (_OPTIONS["cpp17"] and "C++17" or "C++20")
    warnings "Extra"
    files { "include/**.h", "src/**.cpp" }
    includedirs { "include", raylib }
    filter "system:windows"
        -- Resolve Raylib's CloseWindow before the inherited User32 library.
        dependson { "raylib" }
        libdirs { "%{cfg.targetdir}" }
        links { "raylib.lib", "opengl32", "gdi32", "winmm" }

    filter "system:macosx"
        links { "raylib", "OpenGL.framework", "Cocoa.framework", "IOKit.framework", "CoreAudio.framework", "CoreVideo.framework" }

    filter {}
