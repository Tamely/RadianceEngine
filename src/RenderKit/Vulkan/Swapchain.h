#pragma once

#include "Device.h"

#include <array>
#include <vector>

namespace gfx::vk
{
    // The swapchain owns everything whose lifetime depends on the drawable size.
    class Swapchain
    {
    public:
        explicit Swapchain(const Device& device) : device(device) {}
        ~Swapchain();

        Swapchain(const Swapchain&) = delete;
        Swapchain& operator=(const Swapchain&) = delete;

        static constexpr VkFormat format = VK_FORMAT_B8G8R8A8_UNORM;
        VkExtent2D size{};
        uint32_t minimumImages = 2;

        uint32_t imageCount() const { return targets.size(); }

        void rebuild();
        bool begin(const std::array<float, 4>& background);
        void present();

        VkCommandBuffer commands{};

    private:
        struct Target
        {
            VkImage image{};
            VkImageView view{};
            VkSemaphore finished{};
        };

        const Device& device;
        VkSwapchainKHR chain{};
        std::vector<Target> targets;
        uint32_t index = 0;

        VkCommandPool pool{};
        VkSemaphore acquired{};

        void release();
        void createTargets();
        void createCommands();
        void transition(bool toDisplay);
    };
}
