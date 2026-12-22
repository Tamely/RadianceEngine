#include "Swapchain.h"

#include <algorithm>

using namespace gfx::vk;

void Swapchain::transition(bool toDisplay)
{
    // Each frame clears the entire image. Previous pixels can be discarded.
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.image = targets[index].image;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

    const auto color = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    auto destination = color;

    if (toDisplay)
    {
        barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        destination = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
    }
    else
    {
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    }

    vkCmdPipelineBarrier(commands, color, destination, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

bool Swapchain::begin(const std::array<float, 4>& background)
{
    if (!chain)
        return false;

    const auto status = vkAcquireNextImageKHR(device.handle, chain, UINT64_MAX, acquired, {}, &index);
    if (status == VK_ERROR_OUT_OF_DATE_KHR)
    {
        size = {};
        return false;
    }
    check(status);

    check(vkResetCommandPool(device.handle, pool, 0));

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    check(vkBeginCommandBuffer(commands, &begin));

    transition(false);

    VkRenderingAttachmentInfo color{};
    color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color.imageView = targets[index].view;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    std::copy(background.begin(), background.end(), color.clearValue.color.float32);

    VkRenderingInfo pass{};
    pass.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    pass.renderArea.extent = size;
    pass.layerCount = 1;
    pass.colorAttachmentCount = 1;
    pass.pColorAttachments = &color;

    vkCmdBeginRendering(commands, &pass);
    return true;
}

void Swapchain::present()
{
    vkCmdEndRendering(commands);
    transition(true);
    check(vkEndCommandBuffer(commands));

    const VkPipelineStageFlags wait = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    const auto& target = targets[index];

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &acquired;
    submit.pWaitDstStageMask = &wait;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commands;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &target.finished;
    check(vkQueueSubmit(device.queue, 1, &submit, {}));

    VkPresentInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &target.finished;
    info.swapchainCount = 1;
    info.pSwapchains = &chain;
    info.pImageIndices = &index;

    const auto result = vkQueuePresentKHR(device.queue, &info);

    // One frame in flight keeps command reuse simple. Use per-frame fences
    // and command pools when the CPU needs to prepare the next frame early.
    check(vkQueueWaitIdle(device.queue));

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        size = {};
    else
        check(result);
}
