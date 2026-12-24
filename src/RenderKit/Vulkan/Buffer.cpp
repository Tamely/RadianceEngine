#include "Buffer.h"

#include <cstring>
#include <stdexcept>
#include <utility>

using namespace gfx::vk;

void Buffer::allocate(VkDeviceSize bytes, VkBufferUsageFlags usage)
{
    if (!bytes)
        throw std::invalid_argument("Buffer size must be nonzero");

    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = bytes;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    // Keep the current allocation intact until the replacement is fully bound.
    Buffer next(device);
    VkBuffer buffer{};
    check(vkCreateBuffer(device.handle, &info, nullptr, &buffer));
    next.handle = buffer;

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(device.handle, next.handle, &requirements);

    // Direct uploads need CPU-visible memory. Coherent writes need no explicit flush.
    constexpr auto properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = device.findMemoryType(requirements.memoryTypeBits, properties);

    VkDeviceMemory storage{};
    check(vkAllocateMemory(device.handle, &allocation, nullptr, &storage));
    next.memory = storage;
    check(vkBindBufferMemory(device.handle, next.handle, next.memory, 0));

    std::swap(handle, next.handle);
    std::swap(memory, next.memory);
    capacity = bytes;
}

void Buffer::upload(std::span<const std::byte> data)
{
    if (data.empty())
        return;

    if (data.size_bytes() > capacity)
        throw std::out_of_range("Upload exceeds the buffer's logical size");

    void* mapped = nullptr;
    check(vkMapMemory(device.handle, memory, 0, data.size_bytes(), 0, &mapped));
    std::memcpy(mapped, data.data(), data.size_bytes());
    vkUnmapMemory(device.handle, memory);
}

Buffer::~Buffer()
{
    if (handle)
        vkDestroyBuffer(device.handle, handle, nullptr);
    if (memory)
        vkFreeMemory(device.handle, memory, nullptr);
}
