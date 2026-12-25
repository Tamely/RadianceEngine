#pragma once

#include "Buffer.h"

#include <span>

namespace gfx::vk
{
    class IndexBuffer final : public Buffer
    {
      public:
        explicit IndexBuffer(const Device& device) : Buffer(device) {}

        void update(const std::span<const uint16_t> indices);
        void bind(VkCommandBuffer commandBuffer) const;
        uint32_t count() const
        {
            return mIndexCount;
        }

      private:
        uint32_t mIndexCount = 0;
    };
} // namespace gfx::vk
