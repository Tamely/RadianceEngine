#pragma once

#include "Buffer.h"

#include <cstdint>
#include <span>

namespace gfx::vk
{
    class StagingBuffer;

    class IndexBuffer final : public Buffer
    {
    public:
        explicit IndexBuffer(const Device& device) : Buffer(device) {}

        void update(std::span<const uint16_t> indices, StagingBuffer& staging);
        void bind(VkCommandBuffer commands) const;
        uint32_t count() const { return mIndexCount; }

    private:
        uint32_t mIndexCount = 0;
    };
}
