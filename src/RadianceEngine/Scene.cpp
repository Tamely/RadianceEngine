#include "Scene.h"

#include <RenderKit/Pipeline.h>
#include <RenderKit/Renderer.h>
#include "Panel.h"

namespace fs = std::filesystem;

int app::runScene(std::string_view backend, const fs::path& executable)
{
    // The build stages the shader files alongside the executable.
    const auto shaders = fs::canonical(executable).parent_path() / "shaders";
    auto pipeline = gfx::Pipeline::build(backend, "RadianceEngine", shaders, "triangle");

    gfx::Frame frame;
    frame.overlay = drawPanel;

    while (pipeline->pollEvents())
    {
        // Update the scene here. The renderer reads these values on every draw.
        // frame.tint = { 0.7f, 0.9f, 1.0f, 1.0f };
        gfx::Renderer::render(*pipeline, frame);
    }

    return 0;
}
