#include "Swapchain.h"

#include <algorithm>

using namespace gfx::vk;

void Swapchain::rebuild()
{
    release();

    VkSurfaceCapabilitiesKHR caps{};
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device.gpu, device.surface, &caps));

    size = caps.currentExtent;
    minimumImages = std::max(2u, caps.minImageCount);

    if (!size.width || !size.height)
        return;

    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = device.surface;
    info.minImageCount = minimumImages;
    info.imageFormat = format;
    info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    info.imageExtent = size;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;

    check(vkCreateSwapchainKHR(device.handle, &info, nullptr, &chain));

    createTargets();
    createCommands();
}

void Swapchain::createTargets()
{
    uint32_t count = 0;
    check(vkGetSwapchainImagesKHR(device.handle, chain, &count, nullptr));

    std::vector<VkImage> images(count);
    check(vkGetSwapchainImagesKHR(device.handle, chain, &count, images.data()));
    targets.resize(count);

    VkSemaphoreCreateInfo semaphore{};
    semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    check(vkCreateSemaphore(device.handle, &semaphore, nullptr, &acquired));

    for (uint32_t i = 0; i < count; ++i)
    {
        auto& target = targets[i];
        target.image = images[i];

        VkImageViewCreateInfo view{};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = target.image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

        // Reuse the presentation semaphore only after this image is acquired again.
        check(vkCreateImageView(device.handle, &view, nullptr, &target.view));
        check(vkCreateSemaphore(device.handle, &semaphore, nullptr, &target.finished));
    }
}

void Swapchain::createCommands()
{
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.queueFamilyIndex = device.family;
    check(vkCreateCommandPool(device.handle, &info, nullptr, &pool));

    VkCommandBufferAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocation.commandPool = pool;
    allocation.commandBufferCount = 1;

    check(vkAllocateCommandBuffers(device.handle, &allocation, &commands));
}

void Swapchain::release()
{
    if (!chain)
        return;

    vkDeviceWaitIdle(device.handle);

    for (const auto& target : targets)
    {
        vkDestroyImageView(device.handle, target.view, nullptr);
        vkDestroySemaphore(device.handle, target.finished, nullptr);
    }

    targets.clear();

    vkDestroyCommandPool(device.handle, pool, nullptr);
    vkDestroySemaphore(device.handle, acquired, nullptr);
    vkDestroySwapchainKHR(device.handle, chain, nullptr);

    pool = {};
    acquired = {};
    chain = {};
}

Swapchain::~Swapchain()
{
    release();
}
