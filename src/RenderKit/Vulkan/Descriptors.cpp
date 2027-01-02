#include "Descriptors.h"
#include "Uniform.h"

using namespace gfx::vk;

void FrameDescriptors::initialize(VkDescriptorSetLayout layout, const UniformBuffer& uniforms)
{
    const auto binding = UniformBuffer::binding();
    const VkDescriptorPoolSize size{binding.descriptorType, binding.descriptorCount};

    VkDescriptorPoolCreateInfo pool{};
    pool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool.maxSets = 1;
    pool.poolSizeCount = 1;
    pool.pPoolSizes = &size;
    check(vkCreateDescriptorPool(mDevice.mHandle, &pool, nullptr, &mPool));

    VkDescriptorSetAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocation.descriptorPool = mPool;
    allocation.descriptorSetCount = 1;
    allocation.pSetLayouts = &layout;
    check(vkAllocateDescriptorSets(mDevice.mHandle, &allocation, &mSet));

    // The buffer stays bound while its matrix contents change each frame.
    const auto buffer = uniforms.descriptorInfo();
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = mSet;
    write.dstBinding = binding.binding;
    write.descriptorType = binding.descriptorType;
    write.descriptorCount = binding.descriptorCount;
    write.pBufferInfo = &buffer;
    vkUpdateDescriptorSets(mDevice.mHandle, 1, &write, 0, nullptr);
}

FrameDescriptors::~FrameDescriptors()
{
    // Destroying the pool also releases its descriptor set.
    if (mPool)
        vkDestroyDescriptorPool(mDevice.mHandle, mPool, nullptr);
}
