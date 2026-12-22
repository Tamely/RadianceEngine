# RadianceEngine

RadianceEngine is a C++20 project for exploring real-time rendering and lighting on macOS. It currently has two standalone modes. The Vulkan mode draws a triangle with adjustable clear and tint colors. The Qt Widgets mode opens a basic desktop window.

## Build and run

Install the Xcode Command Line Tools and [Homebrew](https://brew.sh/). From the repository root, build with `./scripts/build.sh`. The first build downloads Premake, installs missing Homebrew dependencies and restores pinned libraries under `vendor/`.

| Command | Result |
| --- | --- |
| `./bin/Debug/RadianceEngine vulkan` | Start the Vulkan renderer through MoltenVK. This is the default mode. |
| `./bin/Debug/RadianceEngine qt` | Start the Qt window. |
| `./scripts/build.sh Release` | Build an optimized executable in `bin/Release/`. |

## Project layout

- [RadianceEngine](src/RadianceEngine) contains the application entry point, scene and desktop UI.
- [RenderKit](src/RenderKit) handles window creation, Vulkan initialization, drawing and presentation.
- [Vulkan shaders](shaders/vulkan) compile to SPIR-V beside the executable during the build. Rebuild after editing GLSL.
- [Build scripts](scripts) restore dependencies, generate Makefiles and refresh the compilation database.
