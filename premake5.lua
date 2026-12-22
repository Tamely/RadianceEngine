workspace "RadianceEngine"
    location "build"
    startproject "RadianceEngine"

    language "C++"
    cppdialect "C++20"
    toolset "clang"
    warnings "Extra"

    -- Every target can include public headers as <Project/Header.h>.
    includedirs { "src" }
    targetdir "bin/%{cfg.buildcfg}"
    objdir "build/obj/%{cfg.buildcfg}/%{prj.name}"

    configurations { "Debug", "Release" }

    filter "configurations:Debug"
        defines { "DEBUG" }
        symbols "On"
        optimize "Off"

    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "Speed"

    filter {}

include "scripts/dependencies.lua"

-- Projects
include "src/RadianceEngine"
include "src/RenderKit"
