#include "Renderer.h"
#include "Pipeline.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <imgui.h>

void gfx::Renderer::render(Pipeline& pipeline, Frame& frame)
{
    glfwGetFramebufferSize(pipeline.window, &pipeline.width, &pipeline.height);

    // No drawable pixels while minimized. Wait until the window changes.
    if (pipeline.width == 0 || pipeline.height == 0)
    {
        glfwWaitEventsTimeout(0.1);
        return;
    }

    if (!pipeline.begin(frame))
        return;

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
