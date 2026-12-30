#include "Device.h"
#include "Index.h"
#include "Program.h"
#include "Staging.h"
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
            : mProgram(mDevice), mSwapchain(mDevice), mStagingBuffer(mDevice),
              mVertexBuffer(mDevice), mIndexBuffer(mDevice)
        {
            mDevice.initialize(instance, surface);
            mProgram.build(path, Swapchain::sFormat);

            ImGui::CreateContext();
        }

        ~Vulkan() override
        {
            vkDeviceWaitIdle(mDevice.mHandle);

            if (mOverlayReady)
                ImGui_ImplVulkan_Shutdown();

            ImGui::DestroyContext();
        }

    private:
        // Members are destroyed in reverse order, with the device released last.
        Device mDevice;
        Program mProgram;
        Swapchain mSwapchain;
        StagingBuffer mStagingBuffer;
        VertexBuffer mVertexBuffer;
        IndexBuffer mIndexBuffer;
        bool mOverlayReady = false;

        void prepareOverlay()
        {
            ImGui_ImplVulkan_InitInfo info{};
            info.ApiVersion = VK_API_VERSION_1_3;
            info.Instance = mDevice.mInstance;
            info.PhysicalDevice = mDevice.mGpu;
            info.Device = mDevice.mHandle;
            info.QueueFamily = mDevice.mFamily;
            info.Queue = mDevice.mQueue;
            info.DescriptorPoolSize = 64;
            info.MinImageCount = mSwapchain.mMinimumImages;
            info.ImageCount = mSwapchain.imageCount();
            info.UseDynamicRendering = true;

            auto& rendering = info.PipelineInfoMain.PipelineRenderingCreateInfo;
            rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
            rendering.colorAttachmentCount = 1;
            rendering.pColorAttachmentFormats = &Swapchain::sFormat;

            mOverlayReady = ImGui_ImplVulkan_Init(&info);
            if (!mOverlayReady)
                throw std::runtime_error("ImGui could not initialize its Vulkan backend");
        }

        void updateGeometry(const Frame& frame)
        {
            // A new pipeline has empty buffers even if the frame is clean.
            const auto& vertices = frame.mVertices.data();
            if (frame.mVertices.isDirty() || mVertexBuffer.count() != vertices.size())
                mVertexBuffer.update(vertices, mStagingBuffer);

            const auto& indices = frame.mIndices.data();
            if (frame.mIndices.isDirty() || mIndexBuffer.count() != indices.size())
                mIndexBuffer.update(indices, mStagingBuffer);
        }

        bool begin(const Frame& frame) override
        {
            const auto size = mSwapchain.mSize;
            if (size.width != frame.mWidth || size.height != frame.mHeight)
            {
                const auto images = mSwapchain.imageCount();
                const auto minimum = mSwapchain.mMinimumImages;
                mSwapchain.rebuild();

                // ImGui can reuse its resources when only the drawable extent changed.
                if (mOverlayReady &&
                    (images != mSwapchain.imageCount() || minimum != mSwapchain.mMinimumImages))
                {
                    ImGui_ImplVulkan_Shutdown();
                    mOverlayReady = false;
                }
            }

            if (!mSwapchain.begin(frame.mBackground))
                return false;

            updateGeometry(frame);

            if (!mOverlayReady)
                prepareOverlay();

            ImGui_ImplVulkan_NewFrame();
            return true;
        }

        void bind(const Frame& frame) override
        {
            mProgram.bind(mSwapchain.mCommands, mSwapchain.mSize, frame.mTint);
            if (mVertexBuffer.count())
                mVertexBuffer.bind(mSwapchain.mCommands);
            if (mIndexBuffer.count())
                mIndexBuffer.bind(mSwapchain.mCommands);
        }

        void draw() override
        {
            if (mVertexBuffer.count() != 0 && mIndexBuffer.count() != 0)
                vkCmdDrawIndexed(mSwapchain.mCommands, mIndexBuffer.count(), 1, 0, 0, 0);
        }

        void present() override
        {
            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), mSwapchain.mCommands);
            mSwapchain.present();
        }
    };
}

std::unique_ptr<gfx::Pipeline> gfx::VulkanInstance::createPipeline(VkSurfaceKHR surface,
                                                                   const std::filesystem::path& shaders,
                                                                   std::string_view program) const
{
    return std::make_unique<vk::Vulkan>(mInstance, surface, shaders / "vulkan" / program);
}
