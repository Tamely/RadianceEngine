#pragma once

#include "Buffer.h"
#include "UniformData.h"

namespace gfx::vk
{
    class UniformBuffer final : public Buffer
    {
    public:
        explicit UniformBuffer(const Device& device) : Buffer(device) {}

        static VkDescriptorSetLayoutBinding binding();
        VkDescriptorBufferInfo descriptorInfo() const;

        void initialize();
        void update(const UniformData& data);
    };
}
