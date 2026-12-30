#include "Device.h"

#include <VkBootstrap.h>

using namespace gfx::vk;

void Device::initialize(const vkb::Instance& owner, VkSurfaceKHR target)
{
    mInstance = owner.instance;
    mSurface = target;

    VkPhysicalDeviceVulkan13Features features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features.dynamicRendering = VK_TRUE;

    auto adapter = vkb::PhysicalDeviceSelector(owner)
                       .set_surface(mSurface)
                       .set_minimum_version(1, 3)
                       .set_required_features_13(features)
                       .select();

    if (!adapter)
        throw std::runtime_error(adapter.error().message());

    mGpu = adapter.value().physical_device;
    mMemoryProperties = adapter.value().memory_properties;

    auto logical = vkb::DeviceBuilder(adapter.value()).build();
    if (!logical)
        throw std::runtime_error(logical.error().message());

    mHandle = logical.value().device;

    const auto graphics = logical.value().get_queue_index(vkb::QueueType::graphics);
    const auto present = logical.value().get_queue_index(vkb::QueueType::present);

    if (!graphics || !present || graphics.value() != present.value())
        throw std::runtime_error("This renderer requires one graphics and presentation queue");

    mFamily = graphics.value();
    vkGetDeviceQueue(mHandle, mFamily, 0, &mQueue);
    createTransferCommands();
}

void Device::createTransferCommands()
{
    // Keep uploads separate from the swapchain's rendering commands on the same queue.
    VkCommandPoolCreateInfo pool{};
    pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    pool.queueFamilyIndex = mFamily;
    check(vkCreateCommandPool(mHandle, &pool, nullptr, &mTransferPool));

    VkCommandBufferAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocation.commandPool = mTransferPool;
    allocation.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocation.commandBufferCount = 1;
    check(vkAllocateCommandBuffers(mHandle, &allocation, &mTransferCommands));
}

uint32_t Device::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) const
{
    for (uint32_t i = 0; i < mMemoryProperties.memoryTypeCount; ++i)
    {
        const auto flags = mMemoryProperties.memoryTypes[i].propertyFlags;
        if ((typeFilter & (1u << i)) && (flags & properties) == properties)
            return i;
    }

    throw std::runtime_error("No compatible Vulkan memory type for the requested properties");
}

void Device::copyBuffer(VkBuffer source, VkBuffer destination, VkDeviceSize bytes) const
{
    check(vkResetCommandPool(mHandle, mTransferPool, 0));

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(mTransferCommands, &begin));

    const VkBufferCopy region{0, 0, bytes};
    vkCmdCopyBuffer(mTransferCommands, source, destination, 1, &region);

    // Make the uploaded geometry visible to subsequent draws on this queue.
    VkMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT;
    vkCmdPipelineBarrier(mTransferCommands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
                         0, 1, &barrier, 0, nullptr, 0, nullptr);
    check(vkEndCommandBuffer(mTransferCommands));

    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &mTransferCommands;
    check(vkQueueSubmit(mQueue, 1, &submit, {}));

    // Finish reading the shared staging buffer before the next upload overwrites it.
    check(vkQueueWaitIdle(mQueue));
}

Device::~Device()
{
    if (mTransferPool)
        vkDestroyCommandPool(mHandle, mTransferPool, nullptr);
    if (mHandle)
        vkDestroyDevice(mHandle, nullptr);
}
