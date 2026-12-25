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

        void allocate(VkDeviceSize bytes, VkBufferUsageFlags usage);
        void upload(std::span<const std::byte> data);

        VkBuffer mHandle{};

    private:
        const Device& mDevice;
        VkDeviceMemory mMemory{};
        VkDeviceSize mCapacity = 0;
    };
}
