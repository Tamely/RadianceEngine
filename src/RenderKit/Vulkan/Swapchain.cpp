#include "Swapchain.h"

#include <algorithm>

using namespace gfx::vk;

void Swapchain::rebuild()
{
    release();

    VkSurfaceCapabilitiesKHR caps{};
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(mDevice.mGpu, mDevice.mSurface, &caps));

    mSize = caps.currentExtent;
    mMinimumImages = std::max(2u, caps.minImageCount);

    if (!mSize.width || !mSize.height)
        return;

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = mDevice.mSurface;
    info.minImageCount = mMinimumImages;
    info.imageFormat = sFormat;
    info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    info.imageExtent = mSize;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;

    check(vkCreateSwapchainKHR(mDevice.mHandle, &info, nullptr, &mChain));

    createTargets();
}

void Swapchain::createTargets()
{
    uint32_t count = 0;
    check(vkGetSwapchainImagesKHR(mDevice.mHandle, mChain, &count, nullptr));

    std::vector<VkImage> images(count);
    check(vkGetSwapchainImagesKHR(mDevice.mHandle, mChain, &count, images.data()));
    mTargets.resize(count);

    VkSemaphoreCreateInfo semaphore{};
    semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (uint32_t i = 0; i < count; ++i)
    {
        auto& target = mTargets[i];
        target.mImage = images[i];

        VkImageViewCreateInfo view{};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = target.mImage;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = sFormat;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

        // Reuse the presentation semaphore only after this image is acquired again.
        check(vkCreateImageView(mDevice.mHandle, &view, nullptr, &target.mView));
        check(vkCreateSemaphore(mDevice.mHandle, &semaphore, nullptr, &target.mFinished));
    }
}

void Swapchain::release()
{
    if (!mChain)
        return;

    vkDeviceWaitIdle(mDevice.mHandle);

    for (const auto& target : mTargets)
    {
        vkDestroyImageView(mDevice.mHandle, target.mView, nullptr);
        vkDestroySemaphore(mDevice.mHandle, target.mFinished, nullptr);
    }

    mTargets.clear();

    vkDestroySwapchainKHR(mDevice.mHandle, mChain, nullptr);

    mChain = {};
}

Swapchain::~Swapchain()
{
    release();
}
