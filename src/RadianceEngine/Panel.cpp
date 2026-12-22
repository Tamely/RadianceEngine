#include "Panel.h"

#include <imgui.h>

void app::drawPanel(float* background, float* tint)
{
    ImGui::SetNextWindowPos({24, 24}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({320, 152}, ImGuiCond_FirstUseEver);

    if (ImGui::Begin("RadianceEngine"))
    {
        ImGui::Text("%.1f fps", ImGui::GetIO().Framerate);
        ImGui::Separator();

        ImGui::ColorEdit3("Clear", background);
        ImGui::ColorEdit3("Tint", tint);

        // Add widgets here. The backend submits this panel after the scene.
    }

    ImGui::End();
}
