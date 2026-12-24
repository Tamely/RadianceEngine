#include "Renderer.h"
#include "Pipeline.h"

#include <imgui.h>

void gfx::Renderer::render(Pipeline& pipeline, Frame& frame)
{
    if (!frame.width || !frame.height || !pipeline.begin(frame))
        return;

    frame.verticesDirty = false;

    // Gather input before drawing. The backend submits the UI over the scene.
    ImGui::NewFrame();
    if (frame.overlay)
        frame.overlay(frame.background.data(), frame.tint.data());
    ImGui::Render();

    // Bind the shader program and its inputs before issuing geometry.
    pipeline.bind(frame);
    pipeline.draw();

    // Submit the completed frame and make it visible.
    pipeline.present();
}
