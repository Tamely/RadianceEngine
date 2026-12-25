#include "Vulkan.h"

#include <cstdio>
#include <stdexcept>

gfx::VulkanInstance::VulkanInstance()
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

    mInstance = app.value();
}

gfx::VulkanInstance::~VulkanInstance()
{
    // vk-bootstrap releases the debug messenger before destroying the instance.
    vkb::destroy_instance(mInstance);
}
