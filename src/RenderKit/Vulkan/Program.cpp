#include "Program.h"
#include "ShaderFile.h"
#include "Uniform.h"
#include "Vertex.h"

using namespace gfx::vk;

namespace
{
    // The driver only needs these modules during pipeline creation.
    class Shader
    {
    public:
        Shader(VkDevice device, const std::string& path) : mDevice(device)
        {
            const auto words = gfx::readShader<uint32_t>(path);

            VkShaderModuleCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            info.codeSize = words.size() * sizeof(uint32_t);
            info.pCode = words.data();

            check(vkCreateShaderModule(device, &info, nullptr, &mModule));
        }

        ~Shader()
        {
            vkDestroyShaderModule(mDevice, mModule, nullptr);
        }

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        VkPipelineShaderStageCreateInfo stage(VkShaderStageFlagBits type) const
        {
            VkPipelineShaderStageCreateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            info.stage = type;
            info.module = mModule;
            info.pName = "main";
            return info;
        }

    private:
        VkDevice mDevice;
        VkShaderModule mModule{};
    };
}

void Program::createLayout()
{
    const auto binding = UniformBuffer::binding();

    VkDescriptorSetLayoutCreateInfo descriptors{};
    descriptors.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    descriptors.bindingCount = 1;
    descriptors.pBindings = &binding;
    check(vkCreateDescriptorSetLayout(mDevice.mHandle, &descriptors, nullptr, &mDescriptorSetLayout));

    // The vertex shader reads set zero. The fragment shader reads tint at offset zero.
    const VkPushConstantRange tint{VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(float) * 4};

    VkPipelineLayoutCreateInfo layout{};
    layout.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layout.setLayoutCount = 1;
    layout.pSetLayouts = &mDescriptorSetLayout;
    layout.pushConstantRangeCount = 1;
    layout.pPushConstantRanges = &tint;
    check(vkCreatePipelineLayout(mDevice.mHandle, &layout, nullptr, &mLayout));
}

void Program::build(const std::filesystem::path& path, VkFormat format)
{
    const Shader vertex(mDevice.mHandle, path.string() + ".vert.spv");
    const Shader fragment(mDevice.mHandle, path.string() + ".frag.spv");

    const auto stages = std::array{
        vertex.stage(VK_SHADER_STAGE_VERTEX_BIT),
        fragment.stage(VK_SHADER_STAGE_FRAGMENT_BIT)
    };

    createLayout();

    const auto binding = VertexBuffer::binding();
    const auto attributes = VertexBuffer::attributes();

    VkPipelineVertexInputStateCreateInfo input{};
    input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    input.vertexBindingDescriptionCount = 1;
    input.pVertexBindingDescriptions = &binding;
    input.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributes.size());
    input.pVertexAttributeDescriptions = attributes.data();

    VkPipelineInputAssemblyStateCreateInfo assembly{};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // Dynamic viewport and scissor keep the pipeline valid across window resizes.
    VkPipelineViewportStateCreateInfo viewport{};
    viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;

    const VkDynamicState states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamic{};
    dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = states;

    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo samples{};
    samples.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState color{};
    color.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo blend{};
    blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &color;

    VkPipelineRenderingCreateInfo target{};
    target.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    target.colorAttachmentCount = 1;
    target.pColorAttachmentFormats = &format;

    VkGraphicsPipelineCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    info.pNext = &target;
    info.stageCount = stages.size();
    info.pStages = stages.data();
    info.pVertexInputState = &input;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &samples;
    info.pColorBlendState = &blend;
    info.pDynamicState = &dynamic;
    info.layout = mLayout;

    check(vkCreateGraphicsPipelines(mDevice.mHandle, {}, 1, &info, nullptr, &mPipeline));
}

void Program::bind(VkCommandBuffer cmd, VkExtent2D size, VkDescriptorSet descriptorSet,
                   const std::array<float, 4>& tint) const
{
    const VkViewport viewport{0, 0, float(size.width), float(size.height), 0, 1};
    const VkRect2D scissor{{0, 0}, size};

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mPipeline);
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mLayout, 0, 1,
                            &descriptorSet, 0, nullptr);
    vkCmdPushConstants(cmd, mLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(tint), tint.data());
}

Program::~Program()
{
    if (mPipeline)
        vkDestroyPipeline(mDevice.mHandle, mPipeline, nullptr);

    if (mLayout)
        vkDestroyPipelineLayout(mDevice.mHandle, mLayout, nullptr);

    if (mDescriptorSetLayout)
        vkDestroyDescriptorSetLayout(mDevice.mHandle, mDescriptorSetLayout, nullptr);
}
