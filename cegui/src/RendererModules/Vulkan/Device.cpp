/***************************************************************************
 *   Copyright (C) 2027 Florian Richter
 *
 *   Permission is hereby granted, free of charge, to any person obtaining
 *   a copy of this software and associated documentation files (the
 *   "Software"), to deal in the Software without restriction, including
 *   without limitation the rights to use, copy, modify, merge, publish,
 *   distribute, sublicense, and/or sell copies of the Software, and to
 *   permit persons to whom the Software is furnished to do so, subject to
 *   the following conditions:
 *
 *   The above copyright notice and this permission notice shall be
 *   included in all copies or substantial portions of the Software.
 *
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 *   IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 *   OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *   OTHER DEALINGS IN THE SOFTWARE.
 ***************************************************************************/
#include "Device.h"
#include "Shaders.inl"

#include "CEGUI/Exceptions.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace CEGUI
{

namespace
{
//! Push constants of all shaders
struct ShaderParameters
{
    glm::mat4 d_modelViewProjMatrix;
    float d_alphaFactor;
};

constexpr uint32_t DescriptorSetsPerPool = 64;
//! Smallest size of a StreamBuffer
constexpr VkDeviceSize MinBufferSize = 256 * 1024;
//! Largest StreamBuffer that is kept for later
constexpr VkDeviceSize MaxKeptBufferSize = 16 * 1024 * 1024;

constexpr VkImageSubresourceRange AllPixels{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
constexpr VkImageSubresourceLayers AllLayers{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };

//----------------------------------------------------------------------------//
//! Creates a structure in which all members except the type are zero.
template <typename Info>
Info makeInfo(VkStructureType type)
{
    Info info{};
    info.sType = type;
    return info;
}

//----------------------------------------------------------------------------//
VkRect2D toScissor(const Rectf& area)
{
    const auto left = static_cast<int32_t>(std::floor(std::max(area.left(), 0.f)));
    const auto top = static_cast<int32_t>(std::floor(std::max(area.top(), 0.f)));
    const auto right = static_cast<int32_t>(std::ceil(area.right()));
    const auto bottom = static_cast<int32_t>(std::ceil(area.bottom()));
    return { { left, top }, { static_cast<uint32_t>(std::max(right - left, 0)), static_cast<uint32_t>(std::max(bottom - top, 0)) } };
}

//----------------------------------------------------------------------------//
bool isEqual(const VkRect2D& a, const VkRect2D& b)
{
    return a.offset.x == b.offset.x && a.offset.y == b.offset.y && a.extent.width == b.extent.width && a.extent.height == b.extent.height;
}

}

//! Change of the layout of an image and the work that has to wait for it
struct VulkanDevice::ImageBarrier
{
    VkPipelineStageFlags d_sourceStage;
    VkAccessFlags d_sourceAccess;
    VkImageLayout d_oldLayout;
    VkPipelineStageFlags d_targetStage;
    VkAccessFlags d_targetAccess;
    VkImageLayout d_newLayout;

    static constexpr VkPipelineStageFlags ShaderOrTarget = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    static ImageBarrier fromNewToWrite()
    {
        return { VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0, VK_IMAGE_LAYOUT_UNDEFINED,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL };
    }

    static ImageBarrier fromShaderToWrite()
    {
        return { ShaderOrTarget | VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL };
    }

    static ImageBarrier fromWriteToShader()
    {
        return { VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            ShaderOrTarget, VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    }

    static ImageBarrier fromShaderToRead()
    {
        return { ShaderOrTarget | VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL };
    }

    static ImageBarrier fromReadToShader()
    {
        return { VK_PIPELINE_STAGE_TRANSFER_BIT, 0, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            ShaderOrTarget, VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    }
};

//----------------------------------------------------------------------------//
VulkanDevice::StreamBuffer::Range VulkanDevice::StreamBuffer::allocate(VulkanDevice& device, VkDeviceSize size, VkDeviceSize alignment)
{
    VkDeviceSize offset = (d_used + alignment - 1) / alignment * alignment;
    if (d_buffers.empty() || offset + size > d_buffers.back().d_size)
    {
        auto info = makeInfo<VkBufferCreateInfo>(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
        info.size = std::max(size, MinBufferSize);
        if (!d_buffers.empty())
            info.size = std::max(info.size, std::min(d_buffers.back().d_size * 2, MaxKeptBufferSize));
        info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        const VkDevice vkDevice = device.d_settings.d_device;
        // The size stays 0 until everything worked, so that an incomplete buffer is not used
        Buffer& added = d_buffers.emplace_back();
        check(device.vk.vkCreateBuffer(vkDevice, &info, nullptr, &added.d_resources.d_buffer), "create a buffer");

        VkMemoryRequirements requirements;
        device.vk.vkGetBufferMemoryRequirements(vkDevice, added.d_resources.d_buffer, &requirements);
        device.allocateMemory(requirements, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, added.d_resources.d_memory);
        check(device.vk.vkBindBufferMemory(vkDevice, added.d_resources.d_buffer, added.d_resources.d_memory, 0), "bind the memory of a buffer");
        check(device.vk.vkMapMemory(vkDevice, added.d_resources.d_memory, 0, VK_WHOLE_SIZE, 0, &added.d_data), "map the memory of a buffer");
        added.d_size = info.size;
        offset = 0;
    }

    const Buffer& buffer = d_buffers.back();
    d_used = offset + size;
    return { buffer.d_resources.d_buffer, offset, static_cast<std::byte*>(buffer.d_data) + offset };
}

//----------------------------------------------------------------------------//
void VulkanDevice::StreamBuffer::reset(VulkanDevice& device)
{
    d_used = 0;
    if (d_buffers.empty())
        return;

    const bool keepsLast = d_buffers.back().d_size <= MaxKeptBufferSize;
    const size_t destroyedCount = d_buffers.size() - (keepsLast ? 1 : 0);
    for (size_t i = 0; i < destroyedCount; ++i)
        device.destroyNow(d_buffers[i].d_resources);
    d_buffers.erase(d_buffers.begin(), d_buffers.begin() + static_cast<std::ptrdiff_t>(destroyedCount));
}

//----------------------------------------------------------------------------//
void VulkanDevice::StreamBuffer::destroy(VulkanDevice& device)
{
    for (Buffer& buffer : d_buffers)
        device.destroyNow(buffer.d_resources);
    d_buffers.clear();
    d_used = 0;
}

//----------------------------------------------------------------------------//
VulkanDevice::VulkanDevice(const VulkanSettings& settings) :
    d_settings(settings),
    d_frames(settings.d_framesInFlight)
{
    if (!settings.d_getInstanceProcAddr || !settings.d_instance || !settings.d_physicalDevice || !settings.d_device ||
        !settings.d_queue || !settings.d_renderPass || settings.d_framesInFlight == 0)
        throw InvalidRequestException("The Vulkan renderer needs all Vulkan objects of VulkanSettings except the pipeline cache.");

    loadFunctions();

    auto info = makeInfo<VkCommandPoolCreateInfo>(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = settings.d_queueFamily;
    check(vk.vkCreateCommandPool(settings.d_device, &info, nullptr, &d_commandPool), "create a command pool");

    d_linearSampler = createSampler(VK_FILTER_LINEAR);
    d_nearestSampler = createSampler(VK_FILTER_NEAREST);
    createLayouts();
    createTargetRenderPass();
}

//----------------------------------------------------------------------------//
VulkanDevice::~VulkanDevice()
{
    const VkDevice device = d_settings.d_device;
    vk.vkDeviceWaitIdle(device);

    if (d_batch)
        d_freeBatches.push_back(std::move(d_batch));
    for (Frame& frame : d_frames)
    {
        for (auto& batch : frame.d_batches)
            d_freeBatches.push_back(std::move(batch));
        for (VulkanResources& resources : frame.d_garbage)
            destroyNow(resources);
        frame.d_vertices.destroy(*this);
    }
    for (const auto& batch : d_freeBatches)
        batch->d_data.destroy(*this);
    for (VulkanResources& resources : d_garbage)
        destroyNow(resources);

    for (const auto& shaderPipelines : d_pipelines)
        for (const auto& blendPipelines : shaderPipelines)
            for (const VkPipeline pipeline : blendPipelines)
                vk.vkDestroyPipeline(device, pipeline, nullptr);
    for (const VkDescriptorPool pool : d_descriptorPools)
        vk.vkDestroyDescriptorPool(device, pool, nullptr);
    vk.vkDestroyRenderPass(device, d_targetRenderPass, nullptr);
    vk.vkDestroyPipelineLayout(device, d_pipelineLayout, nullptr);
    vk.vkDestroyDescriptorSetLayout(device, d_textureLayout, nullptr);
    vk.vkDestroySampler(device, d_linearSampler, nullptr);
    vk.vkDestroySampler(device, d_nearestSampler, nullptr);
    vk.vkDestroyCommandPool(device, d_commandPool, nullptr);
}

//----------------------------------------------------------------------------//
void VulkanDevice::check(VkResult result, const char* action)
{
    if (result != VK_SUCCESS)
        throw RendererException(String("The Vulkan renderer could not ") + action + ", error " + std::to_string(static_cast<int>(result)));
}

//----------------------------------------------------------------------------//
void VulkanDevice::loadFunctions()
{
    const auto getInstanceFunction = [this](const char* name)
    {
        const PFN_vkVoidFunction function = d_settings.d_getInstanceProcAddr(d_settings.d_instance, name);
        if (!function)
            throw RendererException(String("The Vulkan function ") + name + " was not found.");
        return function;
    };

    reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(getInstanceFunction("vkGetPhysicalDeviceProperties"))(
        d_settings.d_physicalDevice, &d_properties);
    reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties>(getInstanceFunction("vkGetPhysicalDeviceMemoryProperties"))(
        d_settings.d_physicalDevice, &d_memoryProperties);
    if (d_properties.apiVersion < VK_API_VERSION_1_1)
        throw RendererException("The Vulkan renderer needs a graphics card with Vulkan 1.1 or newer.");

    const auto getDeviceFunction = reinterpret_cast<PFN_vkGetDeviceProcAddr>(getInstanceFunction("vkGetDeviceProcAddr"));
#define CEGUI_VULKAN_LOAD(name) \
    vk.name = reinterpret_cast<PFN_##name>(getDeviceFunction(d_settings.d_device, #name)); \
    if (!vk.name) \
        throw RendererException("The Vulkan function " #name " was not found.");
    CEGUI_VULKAN_DEVICE_FUNCTIONS(CEGUI_VULKAN_LOAD)
#undef CEGUI_VULKAN_LOAD
}

//----------------------------------------------------------------------------//
VkSampler VulkanDevice::createSampler(VkFilter filter)
{
    auto info = makeInfo<VkSamplerCreateInfo>(VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO);
    info.magFilter = filter;
    info.minFilter = filter;
    info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkSampler sampler;
    check(vk.vkCreateSampler(d_settings.d_device, &info, nullptr, &sampler), "create a sampler");
    return sampler;
}

//----------------------------------------------------------------------------//
void VulkanDevice::createLayouts()
{
    // Every texture has its own descriptor set with one binding
    VkDescriptorSetLayoutBinding binding{};
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    auto textureInfo = makeInfo<VkDescriptorSetLayoutCreateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO);
    textureInfo.bindingCount = 1;
    textureInfo.pBindings = &binding;
    check(vk.vkCreateDescriptorSetLayout(d_settings.d_device, &textureInfo, nullptr, &d_textureLayout), "create a descriptor set layout");

    const VkDescriptorSetLayout textureLayouts[] = { d_textureLayout, d_textureLayout };
    const VkPushConstantRange parameters{ VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ShaderParameters) };
    auto pipelineInfo = makeInfo<VkPipelineLayoutCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO);
    pipelineInfo.setLayoutCount = 2;
    pipelineInfo.pSetLayouts = textureLayouts;
    pipelineInfo.pushConstantRangeCount = 1;
    pipelineInfo.pPushConstantRanges = &parameters;
    check(vk.vkCreatePipelineLayout(d_settings.d_device, &pipelineInfo, nullptr, &d_pipelineLayout), "create a pipeline layout");
}

//----------------------------------------------------------------------------//
void VulkanDevice::createTargetRenderPass()
{
    VkAttachmentDescription attachment{};
    attachment.format = TargetFormat;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    attachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    const VkAttachmentReference reference{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &reference;

    // Wait for the last use of the texture, and let shaders that use the result wait for the render pass
    VkSubpassDependency dependencies[2]{};
    dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[0].dstSubpass = 0;
    dependencies[0].srcStageMask = ImageBarrier::ShaderOrTarget;
    dependencies[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[0].dstStageMask = ImageBarrier::ShaderOrTarget;
    dependencies[0].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[1].srcSubpass = 0;
    dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[1].dstStageMask = ImageBarrier::ShaderOrTarget;
    dependencies[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    auto info = makeInfo<VkRenderPassCreateInfo>(VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO);
    info.attachmentCount = 1;
    info.pAttachments = &attachment;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 2;
    info.pDependencies = dependencies;
    check(vk.vkCreateRenderPass(d_settings.d_device, &info, nullptr, &d_targetRenderPass), "create a render pass");
}

//----------------------------------------------------------------------------//
VkShaderModule VulkanDevice::createShader(const std::uint32_t* code, size_t size)
{
    auto info = makeInfo<VkShaderModuleCreateInfo>(VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO);
    info.codeSize = size;
    info.pCode = code;
    VkShaderModule shader;
    check(vk.vkCreateShaderModule(d_settings.d_device, &info, nullptr, &shader), "create a shader");
    return shader;
}

//----------------------------------------------------------------------------//
VkPipeline VulkanDevice::getPipeline(DefaultShaderType shader, BlendMode blendMode, bool isTarget)
{
    const bool isPremultiplied = blendMode == BlendMode::RttPremultiplied;
    VkPipeline& pipeline = d_pipelines[static_cast<size_t>(shader)][isPremultiplied][isTarget];
    if (!pipeline)
        pipeline = createPipeline(shader, blendMode, isTarget);
    return pipeline;
}

//----------------------------------------------------------------------------//
VkPipeline VulkanDevice::createPipeline(DefaultShaderType shader, BlendMode blendMode, bool isTarget)
{
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[0].pName = stages[1].pName = "main";

    // The order of the vertex attributes in VertexLayout
    const VkVertexInputAttributeDescription attributes[] = {
        { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
        { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 3 * sizeof(float) },
        { 2, 0, VK_FORMAT_R32G32_SFLOAT, 7 * sizeof(float) },
        { 3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 9 * sizeof(float) },
        { 4, 0, VK_FORMAT_R32G32_UINT, 13 * sizeof(float) } };
    uint32_t attributeCount = 2;
    uint32_t stride = 7 * sizeof(float);
    switch (shader)
    {
    case DefaultShaderType::Textured:
        attributeCount = 3;
        stride = 9 * sizeof(float);
        stages[0].module = createShader(TexturedVert, sizeof(TexturedVert));
        stages[1].module = createShader(TexturedFrag, sizeof(TexturedFrag));
        break;
    case DefaultShaderType::CurveText:
        attributeCount = 5;
        stride = 15 * sizeof(float);
        stages[0].module = createShader(CurveTextVert, sizeof(CurveTextVert));
        stages[1].module = createShader(CurveTextFrag, sizeof(CurveTextFrag));
        break;
    default:
        stages[0].module = createShader(ColouredVert, sizeof(ColouredVert));
        stages[1].module = createShader(ColouredFrag, sizeof(ColouredFrag));
        break;
    }

    const VkVertexInputBindingDescription binding{ 0, stride, VK_VERTEX_INPUT_RATE_VERTEX };
    auto vertexInput = makeInfo<VkPipelineVertexInputStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO);
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = attributeCount;
    vertexInput.pVertexAttributeDescriptions = attributes;

    auto inputAssembly = makeInfo<VkPipelineInputAssemblyStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO);
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    auto viewport = makeInfo<VkPipelineViewportStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO);
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;

    auto rasterization = makeInfo<VkPipelineRasterizationStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO);
    rasterization.polygonMode = VK_POLYGON_MODE_FILL;
    rasterization.cullMode = VK_CULL_MODE_NONE;
    rasterization.lineWidth = 1.f;

    auto multisample = makeInfo<VkPipelineMultisampleStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO);
    multisample.rasterizationSamples = isTarget ? VK_SAMPLE_COUNT_1_BIT : d_settings.d_sampleCount;

    // No tests, but it is needed if the render pass of the application has a depth buffer
    const auto depthStencil = makeInfo<VkPipelineDepthStencilStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO);

    VkPipelineColorBlendAttachmentState blending{};
    blending.blendEnable = VK_TRUE;
    blending.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    if (blendMode == BlendMode::RttPremultiplied)
    {
        blending.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        blending.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blending.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    }
    else
    {
        blending.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blending.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
        blending.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    }
    blending.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    auto colourBlend = makeInfo<VkPipelineColorBlendStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO);
    colourBlend.attachmentCount = 1;
    colourBlend.pAttachments = &blending;

    const VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    auto dynamic = makeInfo<VkPipelineDynamicStateCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO);
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = dynamicStates;

    auto info = makeInfo<VkGraphicsPipelineCreateInfo>(VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO);
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &vertexInput;
    info.pInputAssemblyState = &inputAssembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &rasterization;
    info.pMultisampleState = &multisample;
    info.pDepthStencilState = &depthStencil;
    info.pColorBlendState = &colourBlend;
    info.pDynamicState = &dynamic;
    info.layout = d_pipelineLayout;
    info.renderPass = isTarget ? d_targetRenderPass : d_settings.d_renderPass;
    info.subpass = isTarget ? 0 : d_settings.d_subpass;

    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult result = vk.vkCreateGraphicsPipelines(d_settings.d_device, d_settings.d_pipelineCache, 1, &info, nullptr, &pipeline);
    for (const VkPipelineShaderStageCreateInfo& stage : stages)
        vk.vkDestroyShaderModule(d_settings.d_device, stage.module, nullptr);
    check(result, "create a pipeline");
    return pipeline;
}

//----------------------------------------------------------------------------//
void VulkanDevice::allocateMemory(const VkMemoryRequirements& requirements, VkMemoryPropertyFlags properties, VkDeviceMemory& memory)
{
    auto info = makeInfo<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
    info.allocationSize = requirements.size;
    for (uint32_t i = 0; i < d_memoryProperties.memoryTypeCount; ++i)
    {
        if ((requirements.memoryTypeBits & (1u << i)) && (d_memoryProperties.memoryTypes[i].propertyFlags & properties) == properties)
        {
            info.memoryTypeIndex = i;
            check(vk.vkAllocateMemory(d_settings.d_device, &info, nullptr, &memory), "allocate memory");
            return;
        }
    }
    throw RendererException("The Vulkan renderer could not find a usable type of memory.");
}

//----------------------------------------------------------------------------//
VulkanResources VulkanDevice::createImage(VkFormat format, const VkExtent2D& size, bool isTarget)
{
    VulkanResources resources;
    try
    {
        auto imageInfo = makeInfo<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.format = format;
        imageInfo.extent = { size.width, size.height, 1 };
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        if (isTarget)
            imageInfo.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        check(vk.vkCreateImage(d_settings.d_device, &imageInfo, nullptr, &resources.d_image), "create an image");

        VkMemoryRequirements requirements;
        vk.vkGetImageMemoryRequirements(d_settings.d_device, resources.d_image, &requirements);
        allocateMemory(requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, resources.d_memory);
        check(vk.vkBindImageMemory(d_settings.d_device, resources.d_image, resources.d_memory, 0), "bind the memory of an image");

        auto viewInfo = makeInfo<VkImageViewCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
        viewInfo.image = resources.d_image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = format;
        viewInfo.subresourceRange = AllPixels;
        check(vk.vkCreateImageView(d_settings.d_device, &viewInfo, nullptr, &resources.d_view), "create an image view");

        if (isTarget)
        {
            auto framebufferInfo = makeInfo<VkFramebufferCreateInfo>(VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO);
            framebufferInfo.renderPass = d_targetRenderPass;
            framebufferInfo.attachmentCount = 1;
            framebufferInfo.pAttachments = &resources.d_view;
            framebufferInfo.width = size.width;
            framebufferInfo.height = size.height;
            framebufferInfo.layers = 1;
            check(vk.vkCreateFramebuffer(d_settings.d_device, &framebufferInfo, nullptr, &resources.d_framebuffer), "create a framebuffer");
        }

        createDescriptorSet(resources.d_view, format == TargetFormat, resources);

        const VkCommandBuffer commands = getUploadCommands();
        const VkClearColorValue transparent{};
        addBarrier(commands, resources.d_image, ImageBarrier::fromNewToWrite());
        vk.vkCmdClearColorImage(commands, resources.d_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &transparent, 1, &AllPixels);
        addBarrier(commands, resources.d_image, ImageBarrier::fromWriteToShader());
    }
    catch (...)
    {
        destroyLater(resources);
        throw;
    }
    return resources;
}

//----------------------------------------------------------------------------//
VulkanResources VulkanDevice::createDescriptorSet(VkImageView view, bool isInterpolated)
{
    VulkanResources resources;
    createDescriptorSet(view, isInterpolated, resources);
    return resources;
}

//----------------------------------------------------------------------------//
void VulkanDevice::createDescriptorSet(VkImageView view, bool isInterpolated, VulkanResources& resources)
{
    auto info = makeInfo<VkDescriptorSetAllocateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO);
    info.descriptorSetCount = 1;
    info.pSetLayouts = &d_textureLayout;

    // Pools that were full can have space again, the newest one is the most likely
    for (auto pool = d_descriptorPools.rbegin(); pool != d_descriptorPools.rend() && !resources.d_descriptorSet; ++pool)
    {
        info.descriptorPool = *pool;
        if (vk.vkAllocateDescriptorSets(d_settings.d_device, &info, &resources.d_descriptorSet) != VK_SUCCESS)
            resources.d_descriptorSet = VK_NULL_HANDLE;
    }

    if (!resources.d_descriptorSet)
    {
        const VkDescriptorPoolSize poolSize{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, DescriptorSetsPerPool };
        auto poolInfo = makeInfo<VkDescriptorPoolCreateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO);
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = DescriptorSetsPerPool;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        check(vk.vkCreateDescriptorPool(d_settings.d_device, &poolInfo, nullptr, &info.descriptorPool), "create a descriptor pool");
        d_descriptorPools.push_back(info.descriptorPool);
        check(vk.vkAllocateDescriptorSets(d_settings.d_device, &info, &resources.d_descriptorSet), "create a descriptor set");
    }
    resources.d_descriptorPool = info.descriptorPool;

    const VkDescriptorImageInfo image{ isInterpolated ? d_linearSampler : d_nearestSampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    auto write = makeInfo<VkWriteDescriptorSet>(VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET);
    write.dstSet = resources.d_descriptorSet;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &image;
    vk.vkUpdateDescriptorSets(d_settings.d_device, 1, &write, 0, nullptr);
}

//----------------------------------------------------------------------------//
void VulkanDevice::destroyLater(VulkanResources& resources)
{
    d_garbage.push_back(resources);
    resources = VulkanResources();
}

//----------------------------------------------------------------------------//
void VulkanDevice::destroyNow(VulkanResources& resources)
{
    const VkDevice device = d_settings.d_device;
    if (resources.d_descriptorSet)
        vk.vkFreeDescriptorSets(device, resources.d_descriptorPool, 1, &resources.d_descriptorSet);
    vk.vkDestroyFramebuffer(device, resources.d_framebuffer, nullptr);
    vk.vkDestroyImageView(device, resources.d_view, nullptr);
    vk.vkDestroyImage(device, resources.d_image, nullptr);
    vk.vkDestroyBuffer(device, resources.d_buffer, nullptr);
    vk.vkFreeMemory(device, resources.d_memory, nullptr);
    resources = VulkanResources();
}

//----------------------------------------------------------------------------//
void VulkanDevice::beginFrame(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    if (!commandBuffer || frameIndex >= d_frames.size())
        throw InvalidRequestException("The command buffer is null or the index of the frame is not lower than VulkanSettings::d_framesInFlight.");

    // The graphics card has finished the last frame with this index and all frames before it
    Frame& frame = d_frames[frameIndex];
    for (VulkanResources& resources : frame.d_garbage)
        destroyNow(resources);
    for (auto& batch : frame.d_batches)
        recycle(std::move(batch));
    frame.d_batches.clear();
    frame.d_garbage.clear();
    frame.d_vertices.reset(*this);

    d_currentFrame = &frame;
    d_applicationState = DrawState();
    d_applicationState.d_commandBuffer = commandBuffer;
}

//----------------------------------------------------------------------------//
void VulkanDevice::beginRendering()
{
    if (!d_currentFrame)
        throw InvalidRequestException("VulkanRenderer::beginFrame() should be called before CEGUI is drawn.");

    const VkCommandBuffer commandBuffer = d_applicationState.d_commandBuffer;
    d_applicationState = DrawState();
    d_applicationState.d_commandBuffer = commandBuffer;
}

//----------------------------------------------------------------------------//
void VulkanDevice::recycle(std::unique_ptr<Batch> batch)
{
    batch->d_hasUploads = false;
    batch->d_hasTargets = false;
    batch->d_data.reset(*this);
    d_freeBatches.push_back(std::move(batch));
}

//----------------------------------------------------------------------------//
VulkanDevice::Batch& VulkanDevice::getBatch()
{
    if (d_batch)
        return *d_batch;

    if (d_freeBatches.empty())
    {
        auto info = makeInfo<VkCommandBufferAllocateInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
        info.commandPool = d_commandPool;
        info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        info.commandBufferCount = 2;
        VkCommandBuffer commandBuffers[2];
        check(vk.vkAllocateCommandBuffers(d_settings.d_device, &info, commandBuffers), "create command buffers");

        d_batch = std::make_unique<Batch>();
        d_batch->d_uploads = commandBuffers[0];
        d_batch->d_targets = commandBuffers[1];
    }
    else
    {
        d_batch = std::move(d_freeBatches.back());
        d_freeBatches.pop_back();
    }
    return *d_batch;
}

//----------------------------------------------------------------------------//
void VulkanDevice::beginCommands(VkCommandBuffer commandBuffer)
{
    auto info = makeInfo<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
    info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vk.vkBeginCommandBuffer(commandBuffer, &info), "begin a command buffer");
}

//----------------------------------------------------------------------------//
VkCommandBuffer VulkanDevice::getUploadCommands()
{
    Batch& batch = getBatch();
    if (!batch.d_hasUploads)
    {
        beginCommands(batch.d_uploads);
        batch.d_hasUploads = true;
    }
    return batch.d_uploads;
}

//----------------------------------------------------------------------------//
VkCommandBuffer VulkanDevice::getTargetCommands()
{
    Batch& batch = getBatch();
    if (!batch.d_hasTargets)
    {
        beginCommands(batch.d_targets);
        batch.d_hasTargets = true;
        d_targetState = DrawState();
        d_targetState.d_commandBuffer = batch.d_targets;
    }
    return batch.d_targets;
}

//----------------------------------------------------------------------------//
void VulkanDevice::submit()
{
    if (auto batch = submitBatch())
        d_currentFrame->d_batches.push_back(std::move(batch));

    d_currentFrame->d_garbage.insert(d_currentFrame->d_garbage.end(), d_garbage.begin(), d_garbage.end());
    d_garbage.clear();
}

//----------------------------------------------------------------------------//
std::unique_ptr<VulkanDevice::Batch> VulkanDevice::submitBatch()
{
    if (!d_batch)
        return nullptr;

    endTarget();
    VkCommandBuffer commandBuffers[2];
    uint32_t count = 0;
    if (d_batch->d_hasUploads)
        commandBuffers[count++] = d_batch->d_uploads;
    if (d_batch->d_hasTargets)
        commandBuffers[count++] = d_batch->d_targets;
    for (uint32_t i = 0; i < count; ++i)
        check(vk.vkEndCommandBuffer(commandBuffers[i]), "end a command buffer");

    auto info = makeInfo<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
    info.commandBufferCount = count;
    info.pCommandBuffers = commandBuffers;
    check(vk.vkQueueSubmit(d_settings.d_queue, 1, &info, VK_NULL_HANDLE), "submit its command buffers");
    return std::move(d_batch);
}

//----------------------------------------------------------------------------//
void VulkanDevice::addBarrier(VkCommandBuffer commandBuffer, VkImage image, const ImageBarrier& barrier)
{
    auto info = makeInfo<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    info.srcAccessMask = barrier.d_sourceAccess;
    info.dstAccessMask = barrier.d_targetAccess;
    info.oldLayout = barrier.d_oldLayout;
    info.newLayout = barrier.d_newLayout;
    info.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    info.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    info.image = image;
    info.subresourceRange = AllPixels;
    vk.vkCmdPipelineBarrier(commandBuffer, barrier.d_sourceStage, barrier.d_targetStage, 0, 0, nullptr, 0, nullptr, 1, &info);
}

//----------------------------------------------------------------------------//
void VulkanDevice::writeImage(VkImage image, const VkRect2D& area, const void* data, size_t size)
{
    // 16 bytes are the largest pixel, whose size has to divide the offset
    const StreamBuffer::Range range = getBatch().d_data.allocate(*this, size, 16);
    std::memcpy(range.d_data, data, size);

    VkBufferImageCopy copy{};
    copy.bufferOffset = range.d_offset;
    copy.imageSubresource = AllLayers;
    copy.imageOffset = { area.offset.x, area.offset.y, 0 };
    copy.imageExtent = { area.extent.width, area.extent.height, 1 };

    const VkCommandBuffer commands = getUploadCommands();
    addBarrier(commands, image, ImageBarrier::fromShaderToWrite());
    vk.vkCmdCopyBufferToImage(commands, range.d_buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    addBarrier(commands, image, ImageBarrier::fromWriteToShader());
}

//----------------------------------------------------------------------------//
void VulkanDevice::readImage(VkImage image, const VkExtent2D& size, void* data, size_t dataSize)
{
    const StreamBuffer::Range range = getBatch().d_data.allocate(*this, dataSize, 16);
    VkBufferImageCopy copy{};
    copy.bufferOffset = range.d_offset;
    copy.imageSubresource = AllLayers;
    copy.imageExtent = { size.width, size.height, 1 };

    // After everything that was drawn into the image
    const VkCommandBuffer commands = getTargetCommands();
    endTarget();
    addBarrier(commands, image, ImageBarrier::fromShaderToRead());
    vk.vkCmdCopyImageToBuffer(commands, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, range.d_buffer, 1, &copy);
    addBarrier(commands, image, ImageBarrier::fromReadToShader());

    auto barrier = makeInfo<VkMemoryBarrier>(VK_STRUCTURE_TYPE_MEMORY_BARRIER);
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    vk.vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);

    auto batch = submitBatch();
    check(vk.vkQueueWaitIdle(d_settings.d_queue), "wait for the graphics card");
    std::memcpy(data, range.d_data, dataSize);
    recycle(std::move(batch));
}

//----------------------------------------------------------------------------//
void VulkanDevice::beginTarget(VkFramebuffer framebuffer, const VkExtent2D& size)
{
    const VkCommandBuffer commands = getTargetCommands();
    if (d_activeFramebuffer == framebuffer)
        return;

    endTarget();
    auto info = makeInfo<VkRenderPassBeginInfo>(VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO);
    info.renderPass = d_targetRenderPass;
    info.framebuffer = framebuffer;
    info.renderArea.extent = size;
    vk.vkCmdBeginRenderPass(commands, &info, VK_SUBPASS_CONTENTS_INLINE);
    d_activeFramebuffer = framebuffer;
}

//----------------------------------------------------------------------------//
void VulkanDevice::endTarget()
{
    if (!d_activeFramebuffer)
        return;

    vk.vkCmdEndRenderPass(d_batch->d_targets);
    d_activeFramebuffer = VK_NULL_HANDLE;
}

//----------------------------------------------------------------------------//
void VulkanDevice::clearTarget(VkFramebuffer framebuffer, const VkExtent2D& size)
{
    beginTarget(framebuffer, size);
    VkClearAttachment attachment{};
    attachment.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    const VkClearRect area{ { { 0, 0 }, size }, 0, 1 };
    vk.vkCmdClearAttachments(d_batch->d_targets, 1, &attachment, 1, &area);
}

//----------------------------------------------------------------------------//
void VulkanDevice::draw(const VulkanDrawCall& drawCall)
{
    const VkRect2D scissor = toScissor(drawCall.d_clipArea);
    if (d_target.d_viewport.empty() || scissor.extent.width == 0 || scissor.extent.height == 0)
        return;

    const bool isTarget = d_target.d_framebuffer != VK_NULL_HANDLE;
    if (!isTarget && !d_currentFrame)
        throw InvalidRequestException("VulkanRenderer::beginFrame() should be called before CEGUI is drawn.");
    const VkPipeline pipeline = getPipeline(drawCall.d_shader, drawCall.d_blendMode, isTarget);
    if (isTarget)
        beginTarget(d_target.d_framebuffer, d_target.d_framebufferSize);
    DrawState& state = isTarget ? d_targetState : d_applicationState;
    const VkCommandBuffer commands = state.d_commandBuffer;

    if (state.d_pipeline != pipeline)
    {
        vk.vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        state.d_pipeline = pipeline;
    }

    if (state.d_viewport != d_target.d_viewport)
    {
        // The negative height turns the y axis, which points up in the matrices of CEGUI
        const Rectf& area = d_target.d_viewport;
        const VkViewport viewport{ area.left(), area.bottom(), area.getWidth(), -area.getHeight(), 0.f, 1.f };
        vk.vkCmdSetViewport(commands, 0, 1, &viewport);
        state.d_viewport = area;
    }

    if (!isEqual(state.d_scissor, scissor))
    {
        vk.vkCmdSetScissor(commands, 0, 1, &scissor);
        state.d_scissor = scissor;
    }

    for (uint32_t i = 0; i < drawCall.d_textures.size(); ++i)
    {
        const VkDescriptorSet texture = drawCall.d_textures[i];
        if (!texture || state.d_textures[i] == texture)
            continue;
        vk.vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_GRAPHICS, d_pipelineLayout, i, 1, &texture, 0, nullptr);
        state.d_textures[i] = texture;
    }

    const ShaderParameters parameters{ *drawCall.d_matrix, drawCall.d_alpha };
    vk.vkCmdPushConstants(commands, d_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(parameters), &parameters);

    // A multiple of the vertex size as the offset allows to draw all geometry without binding the buffer again
    const VkDeviceSize size = drawCall.d_vertexData->size() * sizeof(float);
    const VkDeviceSize vertexSize = size / drawCall.d_vertexCount;
    StreamBuffer& buffer = isTarget ? d_batch->d_data : d_currentFrame->d_vertices;
    const StreamBuffer::Range vertices = buffer.allocate(*this, size, vertexSize);
    std::memcpy(vertices.d_data, drawCall.d_vertexData->data(), size);
    if (state.d_vertexBuffer != vertices.d_buffer)
    {
        const VkDeviceSize start = 0;
        vk.vkCmdBindVertexBuffers(commands, 0, 1, &vertices.d_buffer, &start);
        state.d_vertexBuffer = vertices.d_buffer;
    }
    vk.vkCmdDraw(commands, drawCall.d_vertexCount, 1, static_cast<uint32_t>(vertices.d_offset / vertexSize), 0);
}

}
