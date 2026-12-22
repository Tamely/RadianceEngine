#include "Device.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cstdio>

using namespace gfx::vk;

void Device::initialize(GLFWwindow* window)
{
    // vk-bootstrap enables the portability extensions advertised by MoltenVK.
    vkb::InstanceBuilder builder;
    builder.set_app_name("RadianceEngine").require_api_version(1, 3);

#ifdef DEBUG
    auto system = vkb::SystemInfo::get_system_info();
    if (!system)
        throw std::runtime_error(system.error().message());

    if (system.value().validation_layers_available)
    {
        // Include the layer's startup report without the loader's full search trace.
        builder.enable_validation_layers()
            .use_default_debug_messenger()
            .set_debug_messenger_type(VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                      VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
            .add_debug_messenger_severity(VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT);
    }
    else
    {
        std::fputs("VK_LAYER_KHRONOS_validation unavailable. Running without validation.\n", stderr);
    }
#endif

    auto app = builder.build();
    if (!app)
        throw std::runtime_error(app.error().message());

    instance = app.value();
    check(glfwCreateWindowSurface(instance, window, nullptr, &surface));

    VkPhysicalDeviceVulkan13Features features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features.dynamicRendering = VK_TRUE;

    auto adapter = vkb::PhysicalDeviceSelector(instance)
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

    // Release the debug messenger before destroying its instance.
    vkb::destroy_instance(instance);
}
