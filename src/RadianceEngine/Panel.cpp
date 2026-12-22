#include "Panel.h"

#include <imgui.h>

void app::drawPanel(float* background, float* tint)
{
    ImGui::SetNextWindowPos({24, 24}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({320, 152}, ImGuiCond_FirstUseEver);

    if (ImGui::Begin("RadianceEngine"))
    {
        const auto& io = ImGui::GetIO();
        ImGui::Text("%.1f FPS  %.2f ms", io.Framerate, io.DeltaTime * 1000.0f);
        ImGui::Text("%.0f x %.0f px", io.DisplaySize.x * io.DisplayFramebufferScale.x,
                    io.DisplaySize.y * io.DisplayFramebufferScale.y);
        ImGui::SameLine();
        ImGui::TextDisabled("  F1 to hide");
        ImGui::Separator();

        ImGui::ColorEdit3("Clear", background);
        ImGui::ColorEdit3("Tint", tint);

        // Add widgets here. The backend submits this panel after the scene.
    }

    ImGui::End();
}
