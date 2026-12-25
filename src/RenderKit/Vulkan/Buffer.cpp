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
    Buffer next(mDevice);
    VkBuffer buffer{};
    check(vkCreateBuffer(mDevice.mHandle, &info, nullptr, &buffer));
    next.mHandle = buffer;

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(mDevice.mHandle, next.mHandle, &requirements);

    // Direct uploads need CPU-visible memory. Coherent writes need no explicit flush.
    constexpr auto properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = mDevice.findMemoryType(requirements.memoryTypeBits, properties);

    VkDeviceMemory storage{};
    check(vkAllocateMemory(mDevice.mHandle, &allocation, nullptr, &storage));
    next.mMemory = storage;
    check(vkBindBufferMemory(mDevice.mHandle, next.mHandle, next.mMemory, 0));

    std::swap(mHandle, next.mHandle);
    std::swap(mMemory, next.mMemory);
    mCapacity = bytes;
}

void Buffer::upload(std::span<const std::byte> data)
{
    if (data.empty())
        return;

    if (data.size_bytes() > mCapacity)
        throw std::out_of_range("Upload exceeds the buffer's logical size");

    void* mapped = nullptr;
    check(vkMapMemory(mDevice.mHandle, mMemory, 0, data.size_bytes(), 0, &mapped));
    std::memcpy(mapped, data.data(), data.size_bytes());
    vkUnmapMemory(mDevice.mHandle, mMemory);
}

Buffer::~Buffer()
{
    if (mHandle)
        vkDestroyBuffer(mDevice.mHandle, mHandle, nullptr);
    if (mMemory)
        vkFreeMemory(mDevice.mHandle, mMemory, nullptr);
}
