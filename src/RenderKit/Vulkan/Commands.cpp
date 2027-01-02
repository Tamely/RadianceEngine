#include "Swapchain.h"
#include "FrameSlot.h"

#include <algorithm>

using namespace gfx::vk;

void Swapchain::transition(VkCommandBuffer commands, bool toDisplay)
{
    // Each frame clears the entire image. Previous pixels can be discarded.
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.image = mTargets[mImageIndex].mImage;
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

bool Swapchain::begin(const FrameSlot& slot, const std::array<float, 4>& background)
{
    if (!mChain)
        return false;

    slot.wait();
    const auto status = vkAcquireNextImageKHR(mDevice.mHandle, mChain, UINT64_MAX,
                                              slot.acquired(), {}, &mImageIndex);
    if (status == VK_ERROR_OUT_OF_DATE_KHR)
    {
        mSize = {};
        return false;
    }
    check(status);
    mSuboptimal = status == VK_SUBOPTIMAL_KHR;

    slot.beginCommands();
    const auto commands = slot.commands();
    transition(commands, false);

    VkRenderingAttachmentInfo color{};
    color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color.imageView = mTargets[mImageIndex].mView;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    std::copy(background.begin(), background.end(), color.clearValue.color.float32);

    VkRenderingInfo pass{};
    pass.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    pass.renderArea.extent = mSize;
    pass.layerCount = 1;
    pass.colorAttachmentCount = 1;
    pass.pColorAttachments = &color;

    vkCmdBeginRendering(commands, &pass);
    return true;
}

void Swapchain::present(const FrameSlot& slot)
{
    vkCmdEndRendering(slot.commands());
    transition(slot.commands(), true);

    // Presentation may still be waiting after a slot's submission fence signals.
    const auto& target = mTargets[mImageIndex];
    slot.submit(target.mFinished);

    VkPresentInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &target.mFinished;
    info.swapchainCount = 1;
    info.pSwapchains = &mChain;
    info.pImageIndices = &mImageIndex;

    const auto result = vkQueuePresentKHR(mDevice.mQueue, &info);

    if (result != VK_ERROR_OUT_OF_DATE_KHR)
        check(result);

    if (mSuboptimal || result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        mSize = {};
}
