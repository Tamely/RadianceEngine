#include "FrameSlot.h"

using namespace gfx::vk;

void FrameSlot::initialize(VkDescriptorSetLayout layout)
{
    mUniformBuffer.initialize();
    mDescriptors.initialize(layout, mUniformBuffer);

    VkCommandPoolCreateInfo pool{};
    pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool.queueFamilyIndex = mDevice.mFamily;
    check(vkCreateCommandPool(mDevice.mHandle, &pool, nullptr, &mPool));

    VkCommandBufferAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocation.commandPool = mPool;
    allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocation.commandBufferCount = 1;
    check(vkAllocateCommandBuffers(mDevice.mHandle, &allocation, &mCommands));

    VkSemaphoreCreateInfo semaphore{};
    semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    check(vkCreateSemaphore(mDevice.mHandle, &semaphore, nullptr, &mAcquired));

    // The first frame has no previous submission to wait for.
    VkFenceCreateInfo fence{};
    fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    check(vkCreateFence(mDevice.mHandle, &fence, nullptr, &mFence));
}

void FrameSlot::wait() const
{
    check(vkWaitForFences(mDevice.mHandle, 1, &mFence, VK_TRUE, UINT64_MAX));
}

void FrameSlot::beginCommands() const
{
    check(vkResetCommandPool(mDevice.mHandle, mPool, 0));

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(mCommands, &begin));
}

void FrameSlot::submit(VkSemaphore finished) const
{
    check(vkEndCommandBuffer(mCommands));

    const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &mAcquired;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &mCommands;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &finished;

    // A skipped acquisition must leave the fence signaled for the next attempt.
    check(vkResetFences(mDevice.mHandle, 1, &mFence));
    check(vkQueueSubmit(mDevice.mQueue, 1, &submit, mFence));
}

FrameSlot::~FrameSlot()
{
    if (mFence)
        vkDestroyFence(mDevice.mHandle, mFence, nullptr);
    if (mAcquired)
        vkDestroySemaphore(mDevice.mHandle, mAcquired, nullptr);
    if (mPool)
        vkDestroyCommandPool(mDevice.mHandle, mPool, nullptr);
}
