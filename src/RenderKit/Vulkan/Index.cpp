#include "Index.h"

#include <limits>
#include <stdexcept>

using namespace gfx::vk;

void IndexBuffer::update(const std::span<const uint16_t> indices)
{
    if (indices.size() > std::numeric_limits<uint32_t>::max())
        throw std::length_error("Too many indices for a single Vulkan draw call");

    if (indices.size_bytes() > capacityBytes())
        allocate(indices.size_bytes(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT);

    upload(std::as_bytes(indices));
    mIndexCount = static_cast<uint32_t>(indices.size());
}

void IndexBuffer::bind(VkCommandBuffer commandBuffer) const
{
    vkCmdBindIndexBuffer(commandBuffer, mHandle, 0, VK_INDEX_TYPE_UINT16);
}
