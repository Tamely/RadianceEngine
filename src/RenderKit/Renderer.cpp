#include "Renderer.h"
#include "Pipeline.h"

#include <imgui.h>

void gfx::Renderer::render(Pipeline& pipeline, Frame& frame)
{
    if (!frame.mWidth || !frame.mHeight || !pipeline.begin(frame))
        return;

    frame.mVertices.markClean();
    frame.mIndices.markClean();

    // Gather input before drawing. The backend submits the UI over the scene.
    ImGui::NewFrame();
    if (frame.mOverlay)
        frame.mOverlay(frame.mBackground.data(), frame.mTint.data());
    ImGui::Render();

    // Bind the shader program and its inputs before issuing geometry.
    pipeline.bind(frame);
    pipeline.draw();

    // Submit the completed frame and make it visible.
    pipeline.present();
}
