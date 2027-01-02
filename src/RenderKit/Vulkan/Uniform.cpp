#include "Uniform.h"

#include <cstddef>
#include <span>
#include <type_traits>

using namespace gfx::vk;

static_assert(std::is_standard_layout_v<gfx::UniformData>);
static_assert(std::is_trivially_copyable_v<gfx::UniformData>);
static_assert(offsetof(gfx::UniformData, mModel) == 0);
static_assert(offsetof(gfx::UniformData, mView) == 64);
static_assert(offsetof(gfx::UniformData, mProjection) == 128);
static_assert(sizeof(gfx::UniformData) == 192);

VkDescriptorSetLayoutBinding UniformBuffer::binding()
{
    return {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
}

VkDescriptorBufferInfo UniformBuffer::descriptorInfo() const
{
    return {mHandle, 0, sizeof(UniformData)};
}

void UniformBuffer::initialize()
{
    constexpr auto properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    allocate(sizeof(UniformData), properties, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
}

void UniformBuffer::update(const UniformData& data)
{
    write(std::as_bytes(std::span{&data, 1}));
}
