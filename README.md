# RadianceEngine

RadianceEngine is a C++20 project for exploring real-time rendering and lighting on macOS. A Qt Widgets window hosts a Vulkan viewport powered by MoltenVK.

## Build and run

Install the Xcode Command Line Tools and [Homebrew](https://brew.sh/). From the repository root, run the commands below. The first build downloads Premake, installs missing Homebrew dependencies and restores pinned libraries under `vendor/`.

```sh
./scripts/build.sh
./bin/Debug/RadianceEngine
```

Press **F1** in the viewport to toggle the ImGui debug overlay. It displays frame rate, frame time and drawable resolution. **Clear** changes the background and **Tint** multiplies the triangle's colors.

For an optimized build, run `./scripts/build.sh Release` and launch `./bin/Release/RadianceEngine`.

## Project layout

- [RadianceEngine](src/RadianceEngine) starts the Qt event loop. The [viewport](src/RadianceEngine/Desktop/Viewport.cpp) handles the native surface, frame scheduling and input for the [debug overlay](src/RadianceEngine/Panel.cpp).
- [RenderKit](src/RenderKit) owns the Vulkan instance, device, swapchain and rendering pipeline. Qt wraps the instance and supplies the presentation surface.
- [Vulkan shaders](shaders/vulkan) compile to SPIR-V beside the executable during the build. Rebuild after editing GLSL.
- [Build scripts](scripts) restore dependencies, generate Makefiles and refresh the compilation database.
