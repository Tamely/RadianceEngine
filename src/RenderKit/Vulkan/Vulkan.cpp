#include "Device.h"
#include "FrameSlot.h"
#include "Index.h"
#include "Program.h"
#include "Staging.h"
#include "Swapchain.h"
#include "Vertex.h"

#include "Renderer.h"
#include "Vulkan.h"

#include <imgui.h>
#include <imgui_impl_vulkan.h>

#include <array>
#include <cstddef>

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
            for (auto& slot : mFrames)
                slot.initialize(mProgram.descriptorSetLayout());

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
        std::array<FrameSlot, 2> mFrames{FrameSlot{mDevice}, FrameSlot{mDevice}};
        std::size_t mCurrentFrame = 0;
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
            const auto& indices = frame.mIndices.data();
            const bool updateVertices = frame.mVertices.isDirty() || mVertexBuffer.count() != vertices.size();
            const bool updateIndices = frame.mIndices.isDirty() || mIndexBuffer.count() != indices.size();
            if (!updateVertices && !updateIndices)
                return;

            // Both slots read the same geometry. Finish the other draw before replacing its buffers.
            mFrames[(mCurrentFrame + 1) % mFrames.size()].wait();
            if (updateVertices)
                mVertexBuffer.update(vertices, mStagingBuffer);
            if (updateIndices)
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

            auto& slot = mFrames[mCurrentFrame];
            if (!mSwapchain.begin(slot, frame.mBackground))
                return false;

            updateGeometry(frame);
            slot.update(frame.mUniforms);

            if (!mOverlayReady)
                prepareOverlay();

            ImGui_ImplVulkan_NewFrame();
            return true;
        }

        void bind(const Frame& frame) override
        {
            const auto& slot = mFrames[mCurrentFrame];
            mProgram.bind(slot.commands(), mSwapchain.mSize, slot.descriptorSet(), frame.mTint);
            if (mVertexBuffer.count())
                mVertexBuffer.bind(slot.commands());
            if (mIndexBuffer.count())
                mIndexBuffer.bind(slot.commands());
        }

        void draw() override
        {
            if (mVertexBuffer.count() != 0 && mIndexBuffer.count() != 0)
                vkCmdDrawIndexed(mFrames[mCurrentFrame].commands(), mIndexBuffer.count(), 1, 0, 0, 0);
        }

        void present() override
        {
            const auto& slot = mFrames[mCurrentFrame];
            ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), slot.commands());
            mSwapchain.present(slot);
            mCurrentFrame = (mCurrentFrame + 1) % mFrames.size();
        }
    };
}

std::unique_ptr<gfx::Pipeline> gfx::VulkanInstance::createPipeline(VkSurfaceKHR surface,
                                                                   const std::filesystem::path& shaders,
                                                                   std::string_view program) const
{
    return std::make_unique<vk::Vulkan>(mInstance, surface, shaders / "vulkan" / program);
}
