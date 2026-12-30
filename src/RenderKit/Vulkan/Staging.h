#pragma once

#include "Buffer.h"

#include <span>

namespace gfx::vk
{
    class StagingBuffer final : public Buffer
    {
    public:
        explicit StagingBuffer(const Device& device) : Buffer(device) {}

        void update(std::span<const std::byte> data);
    };
}
