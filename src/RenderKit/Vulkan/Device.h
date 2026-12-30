#pragma once

#include <vulkan/vulkan.h>

#include <source_location>
#include <stdexcept>
#include <string>

namespace vkb
{
    struct Instance;
}

namespace gfx::vk
{
    inline void check(VkResult result, std::source_location where = std::source_location::current())
    {
        if (result < 0)
            throw std::runtime_error("Vulkan error " + std::to_string(result) + " in " + where.function_name());
    }

    // Device resources outlive every shader, command buffer and swapchain.
    struct Device
    {
        Device() = default;
        ~Device();

        Device(const Device&) = delete;
        Device& operator=(const Device&) = delete;

        void initialize(const vkb::Instance& owner, VkSurfaceKHR target);
        uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const;
        void copyBuffer(VkBuffer source, VkBuffer destination, VkDeviceSize bytes) const;

        // Both handles are borrowed for the lifetime of this device.
        VkInstance mInstance{};
        VkSurfaceKHR mSurface{};
        VkPhysicalDevice mGpu{};
        VkDevice mHandle{};

        uint32_t mFamily{};
        VkQueue mQueue{};

    private:
        void createTransferCommands();

        VkPhysicalDeviceMemoryProperties mMemoryProperties{};
        VkCommandPool mTransferPool{};
        VkCommandBuffer mTransferCommands{};
    };
}
