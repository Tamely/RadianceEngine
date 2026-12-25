#include "Device.h"
#include "Program.h"
#include "Swapchain.h"
#include "Vertex.h"

#include "Renderer.h"
#include "Vulkan.h"

#include <imgui.h>
#include <imgui_impl_vulkan.h>

namespace gfx::vk
{
    class Vulkan final : public Pipeline
    {
    public:
        Vulkan(const vkb::Instance& instance, VkSurfaceKHR surface, const std::filesystem::path& path)
            : program(device), swapchain(device), vertexBuffer(device)
        {
            device.initialize(instance, surface);
            program.build(path, Swapchain::format);

            ImGui::CreateContext();
        }

        ~Vulkan() override
        {
            vkDeviceWaitIdle(device.handle);

            if (overlayReady)
                ImGui_ImplVulkan_Shutdown();

            ImGui::DestroyContext();
        }

    private:
        // Members are destroyed in reverse order, with the device released last.
        Device device;
        Program program;
        Swapchain swapchain;
        VertexBuffer vertexBuffer;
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
            if (size.width != frame.width || size.height != frame.height)
            {
                const auto images = swapchain.imageCount();
                const auto minimum = swapchain.minimumImages;
                swapchain.rebuild();

                // ImGui can reuse its resources when only the drawable extent changed.
                if (overlayReady && (images != swapchain.imageCount() || minimum != swapchain.minimumImages))
                {
                    ImGui_ImplVulkan_Shutdown();
                    overlayReady = false;
                }
            }

            if (!swapchain.begin(frame.background))
                return false;

            // A recreated pipeline starts with an empty buffer even if the frame is clean.
            const auto& vertices = frame.vertices();
            if (frame.hasDirtyVertices() || vertexBuffer.count() != vertices.size())
                vertexBuffer.update(vertices);

            if (!overlayReady)
                prepareOverlay();

            ImGui_ImplVulkan_NewFrame();
            return true;
        }

        void bind(const Frame& frame) override
        {
            program.bind(swapchain.commands, swapchain.size, frame.tint);
            if (vertexBuffer.count())
                vertexBuffer.bind(swapchain.commands);
        }

        void draw() override
        {
            if (const auto count = vertexBuffer.count())
                vkCmdDraw(swapchain.commands, count, 1, 0, 0);
        }

        void present() override
        {
            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), swapchain.commands);
            swapchain.present();
        }
    };
}

std::unique_ptr<gfx::Pipeline> gfx::VulkanInstance::createPipeline(VkSurfaceKHR surface,
                                                                   const std::filesystem::path& shaders,
                                                                   std::string_view program) const
{
    return std::make_unique<vk::Vulkan>(instance, surface, shaders / "vulkan" / program);
}
