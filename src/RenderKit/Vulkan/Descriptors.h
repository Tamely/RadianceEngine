#pragma once

#include "Device.h"

namespace gfx::vk
{
    class UniformBuffer;

    // Each frame slot owns its scene descriptor set. ImGui manages its own pool.
    class FrameDescriptors
    {
    public:
        explicit FrameDescriptors(const Device& device) : mDevice(device) {}
        ~FrameDescriptors();

        FrameDescriptors(const FrameDescriptors&) = delete;
        FrameDescriptors& operator=(const FrameDescriptors&) = delete;

        void initialize(VkDescriptorSetLayout layout, const UniformBuffer& uniforms);
        VkDescriptorSet handle() const { return mSet; }

    private:
        const Device& mDevice;
        VkDescriptorPool mPool{};
        VkDescriptorSet mSet{};
    };
}
