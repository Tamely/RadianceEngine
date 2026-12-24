#include "Device.h"

#include <VkBootstrap.h>

using namespace gfx::vk;

void Device::initialize(const vkb::Instance& owner, VkSurfaceKHR target)
{
    instance = owner.instance;
    surface = target;

    VkPhysicalDeviceVulkan13Features features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features.dynamicRendering = VK_TRUE;

    auto adapter = vkb::PhysicalDeviceSelector(owner)
                       .set_surface(surface)
                       .set_minimum_version(1, 3)
                       .set_required_features_13(features)
                       .select();

    if (!adapter)
        throw std::runtime_error(adapter.error().message());

    gpu = adapter.value().physical_device;
    memoryProperties = adapter.value().memory_properties;

    auto logical = vkb::DeviceBuilder(adapter.value()).build();
    if (!logical)
        throw std::runtime_error(logical.error().message());

    handle = logical.value().device;

    const auto graphics = logical.value().get_queue_index(vkb::QueueType::graphics);
    const auto present = logical.value().get_queue_index(vkb::QueueType::present);

    if (!graphics || !present || graphics.value() != present.value())
        throw std::runtime_error("This renderer requires one graphics and presentation queue");

    family = graphics.value();
    vkGetDeviceQueue(handle, family, 0, &queue);
}

uint32_t Device::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const
{
    for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i)
    {
        const auto flags = memoryProperties.memoryTypes[i].propertyFlags;
        if ((typeFilter & (1u << i)) && (flags & properties) == properties)
            return i;
    }

    throw std::runtime_error("No compatible Vulkan memory type for the requested properties");
}

Device::~Device()
{
    if (handle)
        vkDestroyDevice(handle, nullptr);
}
