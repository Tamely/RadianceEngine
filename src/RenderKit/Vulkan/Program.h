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
        VkDescriptorSetLayout descriptorSetLayout() const { return mDescriptorSetLayout; }
        void bind(VkCommandBuffer cmd, VkExtent2D size, VkDescriptorSet descriptorSet,
                  const std::array<float, 4>& tint) const;

    private:
        void createLayout();

        const Device& mDevice;
        VkDescriptorSetLayout mDescriptorSetLayout{};
        VkPipelineLayout mLayout{};
        VkPipeline mPipeline{};
    };
}
