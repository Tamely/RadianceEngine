#include "Vertex.h"
#include "Staging.h"

#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>

using namespace gfx::vk;

static_assert(std::is_standard_layout_v<gfx::VertexData>);
static_assert(std::is_trivially_copyable_v<gfx::VertexData>);

VkVertexInputBindingDescription VertexBuffer::binding()
{
    return {0, sizeof(VertexData), VK_VERTEX_INPUT_RATE_VERTEX};
}

std::array<VkVertexInputAttributeDescription, 2> VertexBuffer::attributes()
{
    // Both shader locations read from binding zero.
    return {{
        {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(VertexData, mPos)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(VertexData, mColor)},
    }};
}

void VertexBuffer::update(std::span<const VertexData> vertices, StagingBuffer& staging)
{
    if (vertices.size() > std::numeric_limits<uint32_t>::max())
        throw std::length_error("Too many vertices for a single Vulkan draw");

    staging.update(std::as_bytes(vertices));
    copyFrom(staging, vertices.size_bytes(), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    mVertexCount = static_cast<uint32_t>(vertices.size());
}

void VertexBuffer::bind(VkCommandBuffer commands) const
{
    const VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(commands, 0, 1, &mHandle, &offset);
}
