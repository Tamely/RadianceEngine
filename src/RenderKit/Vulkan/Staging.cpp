#include "Staging.h"

using namespace gfx::vk;

void StagingBuffer::update(std::span<const std::byte> data)
{
    if (data.size_bytes() > capacityBytes())
        allocate(data.size_bytes(), VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 VK_BUFFER_USAGE_TRANSFER_SRC_BIT);

    write(data);
}
