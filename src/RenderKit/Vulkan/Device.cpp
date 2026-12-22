#include "Device.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <VkBootstrap.h>

using namespace gfx::vk;

void Device::initialize(GLFWwindow* window)
{
    // vk-bootstrap enables the portability extensions advertised by MoltenVK.
    auto app = vkb::InstanceBuilder()
                   .set_app_name("RadianceEngine")
                   .require_api_version(1, 3)
                   .build();

    if (!app)
        throw std::runtime_error(app.error().message());

    instance = app.value().instance;
    check(glfwCreateWindowSurface(instance, window, nullptr, &surface));

    VkPhysicalDeviceVulkan13Features features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features.dynamicRendering = VK_TRUE;

    auto adapter = vkb::PhysicalDeviceSelector(app.value())
                       .set_surface(surface)
                       .set_minimum_version(1, 3)
                       .set_required_features_13(features)
                       .select();

    if (!adapter)
        throw std::runtime_error(adapter.error().message());

    gpu = adapter.value().physical_device;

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

Device::~Device()
{
    if (handle)
        vkDestroyDevice(handle, nullptr);

    if (surface)
        vkDestroySurfaceKHR(instance, surface, nullptr);

    if (instance)
        vkDestroyInstance(instance, nullptr);
}
