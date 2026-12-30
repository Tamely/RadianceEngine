#pragma once

#include "Buffer.h"
#include "VertexData.h"

#include <array>
#include <cstdint>
#include <span>

namespace gfx::vk
{
    class StagingBuffer;

    class VertexBuffer final : public Buffer
    {
    public:
        explicit VertexBuffer(const Device& device) : Buffer(device) {}

        static VkVertexInputBindingDescription binding();
        static std::array<VkVertexInputAttributeDescription, 2> attributes();

        void update(std::span<const VertexData> vertices, StagingBuffer& staging);
        void bind(VkCommandBuffer commands) const;
        uint32_t count() const { return mVertexCount; }

    private:
        uint32_t mVertexCount = 0;
    };
}
