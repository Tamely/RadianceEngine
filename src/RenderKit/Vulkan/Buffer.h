#pragma once

#include "Device.h"

#include <cstddef>
#include <span>

namespace gfx::vk
{
    // Owns a buffer and its bound memory. Derived classes define the element type and usage.
    class Buffer
    {
    public:
        virtual ~Buffer();

        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;

        VkDeviceSize capacityBytes() const { return mCapacity; }

    protected:
        explicit Buffer(const Device& device) : mDevice(device) {}

        void allocate(VkDeviceSize bytes, VkMemoryPropertyFlags properties, VkBufferUsageFlags usage);
        void write(std::span<const std::byte> data);

        // Grow the device-local destination as needed, then copy only the active bytes.
        void copyFrom(const Buffer& source, VkDeviceSize bytes, VkBufferUsageFlagBits usage);

        VkBuffer mHandle{};

    private:
        const Device& mDevice;
        VkDeviceMemory mMemory{};
        VkDeviceSize mCapacity = 0;
    };
}
