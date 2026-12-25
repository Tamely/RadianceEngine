#pragma once

#include "Device.h"

#include <array>
#include <filesystem>

namespace gfx::vk
{
    class Program
    {
    public:
        explicit Program(const Device& device) : mDevice(device) {}
        ~Program();

        Program(const Program&) = delete;
        Program& operator=(const Program&) = delete;

        void build(const std::filesystem::path& path, VkFormat format);
        void bind(VkCommandBuffer cmd, VkExtent2D size, const std::array<float, 4>& tint) const;

    private:
        const Device& mDevice;
        VkPipelineLayout mLayout{};
        VkPipeline mPipeline{};
    };
}
