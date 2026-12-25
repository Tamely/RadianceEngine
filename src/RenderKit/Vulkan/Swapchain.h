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
        explicit Swapchain(const Device& device) : mDevice(device) {}
        ~Swapchain();

        Swapchain(const Swapchain&) = delete;
        Swapchain& operator=(const Swapchain&) = delete;

        static constexpr VkFormat sFormat = VK_FORMAT_B8G8R8A8_UNORM;
        VkExtent2D mSize{};
        uint32_t mMinimumImages = 2;

        uint32_t imageCount() const { return mTargets.size(); }

        void rebuild();
        bool begin(const std::array<float, 4>& background);
        void present();

        VkCommandBuffer mCommands{};

    private:
        struct Target
        {
            VkImage mImage{};
            VkImageView mView{};
            VkSemaphore mFinished{};
        };

        const Device& mDevice;
        VkSwapchainKHR mChain{};
        std::vector<Target> mTargets;
        uint32_t mIndex = 0;

        VkCommandPool mPool{};
        VkSemaphore mAcquired{};

        void release();
        void createTargets();
        void createCommands();
        void transition(bool toDisplay);
    };
}
