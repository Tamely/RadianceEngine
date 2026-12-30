#include "Index.h"
#include "Staging.h"

#include <limits>
#include <stdexcept>

using namespace gfx::vk;

void IndexBuffer::update(std::span<const uint16_t> indices, StagingBuffer& staging)
{
    if (indices.size() > std::numeric_limits<uint32_t>::max())
        throw std::length_error("Too many indices for a single Vulkan draw");

    staging.update(std::as_bytes(indices));
    copyFrom(staging, indices.size_bytes(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    mIndexCount = static_cast<uint32_t>(indices.size());
}

void IndexBuffer::bind(VkCommandBuffer commands) const
{
    vkCmdBindIndexBuffer(commands, mHandle, 0, VK_INDEX_TYPE_UINT16);
}
