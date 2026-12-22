project "RadianceEngine"
    kind "ConsoleApp"

    files {
        "**.h", "**.hpp",
        "**.cpp", "**.cc", "**.cxx", "**.mm"
    }

    UseDependencies()

    links { "RenderKit" }
    prebuildcommands { "../scripts/shaders.sh %{cfg.buildcfg}" }
