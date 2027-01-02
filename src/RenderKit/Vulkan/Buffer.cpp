#include "Buffer.h"

#include <cstring>
#include <stdexcept>
#include <utility>

using namespace gfx::vk;

void Buffer::allocate(VkDeviceSize bytes, VkMemoryPropertyFlags properties, VkBufferUsageFlags usage)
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
    std::swap(mMappedMemory, next.mMappedMemory);
    mCapacity = bytes;
}

void Buffer::write(std::span<const std::byte> data)
{
    if (data.empty())
        return;

    if (data.size_bytes() > mCapacity)
        throw std::out_of_range("Write exceeds the buffer's capacity");

    if (!mMappedMemory)
    {
        void* mapped = nullptr;
        check(vkMapMemory(mDevice.mHandle, mMemory, 0, mCapacity, 0, &mapped));
        mMappedMemory = mapped;
    }

    std::memcpy(mMappedMemory, data.data(), data.size_bytes());
}

void Buffer::copyFrom(const Buffer& source, VkDeviceSize bytes, VkBufferUsageFlagBits usage)
{
    if (!bytes)
        return;

    if (bytes > source.mCapacity)
        throw std::out_of_range("Copy exceeds the source buffer's capacity");

    if (bytes > mCapacity)
        allocate(bytes, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage);

    mDevice.copyBuffer(source.mHandle, mHandle, bytes);
}

Buffer::~Buffer()
{
    if (mMappedMemory)
        vkUnmapMemory(mDevice.mHandle, mMemory);
    if (mHandle)
        vkDestroyBuffer(mDevice.mHandle, mHandle, nullptr);
    if (mMemory)
        vkFreeMemory(mDevice.mHandle, mMemory, nullptr);
}
