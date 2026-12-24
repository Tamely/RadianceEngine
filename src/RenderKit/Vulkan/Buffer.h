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

        VkDeviceSize capacityBytes() const { return capacity; }

    protected:
        explicit Buffer(const Device& device) : device(device) {}

        void allocate(VkDeviceSize bytes, VkBufferUsageFlags usage);
        void upload(std::span<const std::byte> data);

        VkBuffer handle{};

    private:
        const Device& device;
        VkDeviceMemory memory{};
        VkDeviceSize capacity = 0;
    };
}
