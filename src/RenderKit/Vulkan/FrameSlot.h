#pragma once

#include "Descriptors.h"
#include "Uniform.h"

namespace gfx::vk
{
    // These resources can be reused together once this submission's fence signals.
    class FrameSlot
    {
    public:
        explicit FrameSlot(const Device& device)
            : mDevice(device), mUniformBuffer(device), mDescriptors(device) {}
        ~FrameSlot();

        FrameSlot(const FrameSlot&) = delete;
        FrameSlot& operator=(const FrameSlot&) = delete;

        void initialize(VkDescriptorSetLayout layout);
        void wait() const;
        void beginCommands() const;
        void submit(VkSemaphore finished) const;

        void update(const UniformData& data) { mUniformBuffer.update(data); }
        VkDescriptorSet descriptorSet() const { return mDescriptors.handle(); }
        VkCommandBuffer commands() const { return mCommands; }
        VkSemaphore acquired() const { return mAcquired; }

    private:
        const Device& mDevice;
        UniformBuffer mUniformBuffer;
        FrameDescriptors mDescriptors;
        VkCommandPool mPool{};
        VkCommandBuffer mCommands{};
        VkSemaphore mAcquired{};
        VkFence mFence{};
    };
}
