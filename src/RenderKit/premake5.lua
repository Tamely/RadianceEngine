-- Public headers live at the top level. Each backend owns its implementation.
project "RenderKit"
    kind "StaticLib"

    files {
        "**.h", "**.hpp",
        "**.cpp",
        "**.mm"
    }
