#include "Device.h"
#include "Program.h"
#include "Swapchain.h"

#include "../Backends.h"
#include "../Renderer.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

namespace gfx::vk
{
    class Vulkan final : public Pipeline
    {
    public:
        Vulkan(const char* title, const std::filesystem::path& path)
            : Pipeline(title), program(device), swapchain(device)
        {
            device.initialize(window);
            program.build(path, Swapchain::format);

            ImGui::CreateContext();
            ImGui_ImplGlfw_InitForVulkan(window, true);
        }

        ~Vulkan() override
        {
            vkDeviceWaitIdle(device.handle);

            if (overlayReady)
                ImGui_ImplVulkan_Shutdown();

            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
        }

    private:
        // Members are destroyed in reverse order, with the device released last.
        Device device;
        Program program;
        Swapchain swapchain;
        bool overlayReady = false;

        void prepareOverlay()
        {
            ImGui_ImplVulkan_InitInfo info{};
            info.ApiVersion = VK_API_VERSION_1_3;
            info.Instance = device.instance;
            info.PhysicalDevice = device.gpu;
            info.Device = device.handle;
            info.QueueFamily = device.family;
            info.Queue = device.queue;
            info.DescriptorPoolSize = 64;
            info.MinImageCount = swapchain.minimumImages;
            info.ImageCount = swapchain.imageCount();
            info.UseDynamicRendering = true;

            auto& rendering = info.PipelineInfoMain.PipelineRenderingCreateInfo;
            rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
            rendering.colorAttachmentCount = 1;
            rendering.pColorAttachmentFormats = &Swapchain::format;

            overlayReady = ImGui_ImplVulkan_Init(&info);
            if (!overlayReady)
                throw std::runtime_error("ImGui could not initialize its Vulkan backend");
        }

        bool begin(const Frame& frame) override
        {
            const auto size = swapchain.size;
            if (size.width != uint32_t(width) || size.height != uint32_t(height))
            {
                if (overlayReady)
                {
                    ImGui_ImplVulkan_Shutdown();
                    overlayReady = false;
                }

                // Only the presentation resources depend on the framebuffer size.
                swapchain.rebuild();
            }

            if (!swapchain.begin(frame.background))
                return false;

            if (!overlayReady)
                prepareOverlay();

            ImGui_ImplVulkan_NewFrame();
            ImGui_ImplGlfw_NewFrame();

            return true;
        }

        void bind(const Frame& frame) override
        {
            program.bind(swapchain.commands, swapchain.size, frame.tint);
        }

        void draw() override
        {
            vkCmdDraw(swapchain.commands, 3, 1, 0, 0);
        }

        void present() override
        {
            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), swapchain.commands);
            swapchain.present();
        }
    };
}

std::unique_ptr<gfx::Pipeline> gfx::makeVulkan(const char* title, const std::filesystem::path& path)
{
    return std::make_unique<vk::Vulkan>(title, path);
}
