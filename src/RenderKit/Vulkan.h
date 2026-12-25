#pragma once

#include "Pipeline.h"

#include <VkBootstrap.h>

#include <filesystem>
#include <memory>
#include <string_view>

namespace gfx
{
    // The host wraps this instance and supplies a surface for each native window.
    class VulkanInstance
    {
    public:
        VulkanInstance();
        ~VulkanInstance();

        VulkanInstance(const VulkanInstance&) = delete;
        VulkanInstance& operator=(const VulkanInstance&) = delete;

        VkInstance handle() const { return mInstance.instance; }

        std::unique_ptr<Pipeline> createPipeline(VkSurfaceKHR surface,
                                                 const std::filesystem::path& shaders,
                                                 std::string_view program) const;

    private:
        vkb::Instance mInstance{};
    };
}
