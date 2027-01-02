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
#include "HeadlessContext.h"

#include "CEGUI/CEGUI.h"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char* name);

namespace
{
constexpr VkFormat Format = VK_FORMAT_R8G8B8A8_UNORM;
constexpr VkImageSubresourceRange AllPixels{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
constexpr VkDeviceSize PixelsSize = RendererTestContext::Width * RendererTestContext::Height * 4;

//! Creates a structure in which all members except the type are zero.
template <typename Info>
Info makeInfo(VkStructureType type)
{
    Info info{};
    info.sType = type;
    return info;
}

void check(VkResult result, const char* name)
{
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(name) + " failed: " + std::to_string(static_cast<int>(result)));
}
#define CHECK(call) check(call, #call)
}

RendererTestContext& RendererTestContext::instance()
{
    static HeadlessContext context;
    return context;
}

HeadlessContext::HeadlessContext()
{
    if (createInstance() && createDevice())
        createTarget();
    else
        std::cout << "No graphics card with Vulkan 1.1 was found" << std::endl;
}

HeadlessContext::~HeadlessContext()
{
    if (d_device)
    {
        for (const Frame& frame : d_frames)
            vkDestroyFence(d_device, frame.d_fence, nullptr);
        vkDestroyCommandPool(d_device, d_commandPool, nullptr);
        vkDestroyFramebuffer(d_device, d_framebuffer, nullptr);
        vkDestroyRenderPass(d_device, d_renderPass, nullptr);
        destroyImage(d_target);
        destroyImage(d_scene);
        vkDestroyBuffer(d_device, d_buffer, nullptr);
        vkFreeMemory(d_device, d_bufferMemory, nullptr);
        vkDestroyDevice(d_device, nullptr);
    }
    if (d_messenger)
        vkDestroyDebugUtilsMessengerEXT(d_instance, d_messenger, nullptr);
    if (d_instance)
        vkDestroyInstance(d_instance, nullptr);
}

bool HeadlessContext::createInstance()
{
    const auto vkCreateInstance = reinterpret_cast<PFN_vkCreateInstance>(vkGetInstanceProcAddr(nullptr, "vkCreateInstance"));
    auto application = makeInfo<VkApplicationInfo>(VK_STRUCTURE_TYPE_APPLICATION_INFO);
    application.apiVersion = VK_API_VERSION_1_1;
    auto info = makeInfo<VkInstanceCreateInfo>(VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO);
    info.pApplicationInfo = &application;

    // Also check that the commands wait for each other
    const VkValidationFeatureEnableEXT enabledFeature = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    auto features = makeInfo<VkValidationFeaturesEXT>(VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT);
    features.enabledValidationFeatureCount = 1;
    features.pEnabledValidationFeatures = &enabledFeature;
    const char* const layer = "VK_LAYER_KHRONOS_validation";
    const char* const extensions[] = { VK_EXT_DEBUG_UTILS_EXTENSION_NAME, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME };
    info.pNext = &features;
    info.enabledLayerCount = 1;
    info.ppEnabledLayerNames = &layer;
    info.enabledExtensionCount = 2;
    info.ppEnabledExtensionNames = extensions;
    const bool isValidated = vkCreateInstance(&info, nullptr, &d_instance) == VK_SUCCESS;
    if (!isValidated)
    {
        std::cout << "The validation layer of Vulkan is not installed" << std::endl;
        info.pNext = nullptr;
        info.enabledLayerCount = 0;
        info.enabledExtensionCount = 0;
        if (vkCreateInstance(&info, nullptr, &d_instance) != VK_SUCCESS)
        {
            d_instance = VK_NULL_HANDLE;
            return false;
        }
    }

#define CEGUI_TEST_VULKAN_LOAD(name) name = reinterpret_cast<PFN_##name>(vkGetInstanceProcAddr(d_instance, #name));
    CEGUI_TEST_VULKAN_FUNCTIONS(CEGUI_TEST_VULKAN_LOAD)
#undef CEGUI_TEST_VULKAN_LOAD

    if (isValidated)
    {
        auto messenger = makeInfo<VkDebugUtilsMessengerCreateInfoEXT>(VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT);
        messenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        messenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        messenger.pfnUserCallback = &HeadlessContext::onMessage;
        messenger.pUserData = this;
        CHECK(vkCreateDebugUtilsMessengerEXT(d_instance, &messenger, nullptr, &d_messenger));
    }
    return true;
}

bool HeadlessContext::createDevice()
{
    VkPhysicalDevice devices[16];
    std::uint32_t deviceCount = 16;
    vkEnumeratePhysicalDevices(d_instance, &deviceCount, devices);

    // CEGUI_TEST_VULKAN_DEVICE is the index of the graphics card, otherwise the first one is used
    const char* const wanted = std::getenv("CEGUI_TEST_VULKAN_DEVICE");
    const std::uint32_t index = wanted ? static_cast<std::uint32_t>(std::atoi(wanted)) : 0;
    if (index >= deviceCount)
        return false;
    d_physicalDevice = devices[index];

    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(d_physicalDevice, &properties);
    VkQueueFamilyProperties families[16];
    std::uint32_t familyCount = 16;
    vkGetPhysicalDeviceQueueFamilyProperties(d_physicalDevice, &familyCount, families);
    while (d_queueFamily < familyCount && !(families[d_queueFamily].queueFlags & VK_QUEUE_GRAPHICS_BIT))
        ++d_queueFamily;
    if (properties.apiVersion < VK_API_VERSION_1_1 || d_queueFamily == familyCount)
        return false;
    std::cout << "Testing Vulkan on " << properties.deviceName << std::endl;

    const float priority = 1.f;
    auto queue = makeInfo<VkDeviceQueueCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO);
    queue.queueFamilyIndex = d_queueFamily;
    queue.queueCount = 1;
    queue.pQueuePriorities = &priority;
    auto info = makeInfo<VkDeviceCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO);
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queue;
    CHECK(vkCreateDevice(d_physicalDevice, &info, nullptr, &d_device));
    vkGetDeviceQueue(d_device, d_queueFamily, 0, &d_queue);

    auto pool = makeInfo<VkCommandPoolCreateInfo>(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.queueFamilyIndex = d_queueFamily;
    CHECK(vkCreateCommandPool(d_device, &pool, nullptr, &d_commandPool));
    for (Frame& frame : d_frames)
    {
        auto commands = makeInfo<VkCommandBufferAllocateInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
        commands.commandPool = d_commandPool;
        commands.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        commands.commandBufferCount = 1;
        CHECK(vkAllocateCommandBuffers(d_device, &commands, &frame.d_commandBuffer));
        auto fence = makeInfo<VkFenceCreateInfo>(VK_STRUCTURE_TYPE_FENCE_CREATE_INFO);
        fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        CHECK(vkCreateFence(d_device, &fence, nullptr, &frame.d_fence));
    }
    return true;
}

VkDeviceMemory HeadlessContext::allocate(const VkMemoryRequirements& requirements, VkMemoryPropertyFlags properties)
{
    VkPhysicalDeviceMemoryProperties memoryProperties;
    vkGetPhysicalDeviceMemoryProperties(d_physicalDevice, &memoryProperties);
    auto info = makeInfo<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
    info.allocationSize = requirements.size;
    while (!(requirements.memoryTypeBits & (1u << info.memoryTypeIndex)) ||
        (memoryProperties.memoryTypes[info.memoryTypeIndex].propertyFlags & properties) != properties)
        ++info.memoryTypeIndex;

    VkDeviceMemory memory;
    CHECK(vkAllocateMemory(d_device, &info, nullptr, &memory));
    return memory;
}

HeadlessContext::Image HeadlessContext::createImage(const VkExtent3D& size, VkImageUsageFlags usage)
{
    Image result;
    auto image = makeInfo<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
    image.imageType = VK_IMAGE_TYPE_2D;
    image.format = Format;
    image.extent = size;
    image.mipLevels = 1;
    image.arrayLayers = 1;
    image.samples = VK_SAMPLE_COUNT_1_BIT;
    image.usage = usage;
    CHECK(vkCreateImage(d_device, &image, nullptr, &result.d_image));
    VkMemoryRequirements requirements;
    vkGetImageMemoryRequirements(d_device, result.d_image, &requirements);
    result.d_memory = allocate(requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    CHECK(vkBindImageMemory(d_device, result.d_image, result.d_memory, 0));

    auto view = makeInfo<VkImageViewCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
    view.image = result.d_image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = Format;
    view.subresourceRange = AllPixels;
    CHECK(vkCreateImageView(d_device, &view, nullptr, &result.d_view));
    return result;
}

void HeadlessContext::destroyImage(Image& image)
{
    vkDestroyImageView(d_device, image.d_view, nullptr);
    vkDestroyImage(d_device, image.d_image, nullptr);
    vkFreeMemory(d_device, image.d_memory, nullptr);
    image = Image();
}

VkImageView HeadlessContext::createSceneImage(const VkClearColorValue& colour)
{
    destroyImage(d_scene);
    d_scene = createImage({ 16, 16, 1 }, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);

    const VkCommandBuffer commands = d_frames[d_frameIndex].d_commandBuffer;
    const auto begin = makeInfo<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
    CHECK(vkBeginCommandBuffer(commands, &begin));
    auto barrier = makeInfo<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = d_scene.d_image;
    barrier.subresourceRange = AllPixels;
    vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    vkCmdClearColorImage(commands, d_scene.d_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &colour, 1, &AllPixels);
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(commands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    CHECK(vkEndCommandBuffer(commands));

    auto submit = makeInfo<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commands;
    CHECK(vkQueueSubmit(d_queue, 1, &submit, VK_NULL_HANDLE));
    CHECK(vkQueueWaitIdle(d_queue));
    return d_scene.d_view;
}

void HeadlessContext::createTarget()
{
    d_target = createImage({ Width, Height, 1 }, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);

    auto buffer = makeInfo<VkBufferCreateInfo>(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
    buffer.size = PixelsSize;
    buffer.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    CHECK(vkCreateBuffer(d_device, &buffer, nullptr, &d_buffer));
    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(d_device, d_buffer, &requirements);
    d_bufferMemory = allocate(requirements, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    CHECK(vkBindBufferMemory(d_device, d_buffer, d_bufferMemory, 0));
    void* pixels = nullptr;
    CHECK(vkMapMemory(d_device, d_bufferMemory, 0, VK_WHOLE_SIZE, 0, &pixels));
    d_pixels = static_cast<const unsigned char*>(pixels);

    VkAttachmentDescription attachment{};
    attachment.format = Format;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    const VkAttachmentReference reference{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &reference;
    const VkSubpassDependency dependencies[] = {
        { VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0 },
        { 0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, 0 } };
    auto renderPass = makeInfo<VkRenderPassCreateInfo>(VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO);
    renderPass.attachmentCount = 1;
    renderPass.pAttachments = &attachment;
    renderPass.subpassCount = 1;
    renderPass.pSubpasses = &subpass;
    renderPass.dependencyCount = 2;
    renderPass.pDependencies = dependencies;
    CHECK(vkCreateRenderPass(d_device, &renderPass, nullptr, &d_renderPass));

    auto framebuffer = makeInfo<VkFramebufferCreateInfo>(VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO);
    framebuffer.renderPass = d_renderPass;
    framebuffer.attachmentCount = 1;
    framebuffer.pAttachments = &d_target.d_view;
    framebuffer.width = Width;
    framebuffer.height = Height;
    framebuffer.layers = 1;
    CHECK(vkCreateFramebuffer(d_device, &framebuffer, nullptr, &d_framebuffer));
}

CEGUI::Renderer& HeadlessContext::createRenderer()
{
    CEGUI::VulkanSettings settings;
    settings.d_getInstanceProcAddr = &vkGetInstanceProcAddr;
    settings.d_instance = d_instance;
    settings.d_physicalDevice = d_physicalDevice;
    settings.d_device = d_device;
    settings.d_queue = d_queue;
    settings.d_queueFamily = d_queueFamily;
    settings.d_renderPass = d_renderPass;
    settings.d_framesInFlight = static_cast<std::uint32_t>(d_frames.size());
    d_renderer = &CEGUI::VulkanRenderer::bootstrapSystem(settings, CEGUI::Sizef(Width, Height));
    return *d_renderer;
}

void HeadlessContext::destroyRenderer()
{
    submit();
    CEGUI::VulkanRenderer::destroySystem();
    d_renderer = nullptr;
}

void HeadlessContext::beginPicture()
{
    submit();

    const Frame& frame = d_frames[d_frameIndex];
    CHECK(vkWaitForFences(d_device, 1, &frame.d_fence, VK_TRUE, UINT64_MAX));
    CHECK(vkResetFences(d_device, 1, &frame.d_fence));
    auto commands = makeInfo<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
    commands.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    CHECK(vkBeginCommandBuffer(frame.d_commandBuffer, &commands));
    d_renderer->beginFrame(frame.d_commandBuffer, static_cast<std::uint32_t>(d_frameIndex));

    VkClearValue black{};
    black.color.float32[3] = 1.f;
    auto renderPass = makeInfo<VkRenderPassBeginInfo>(VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO);
    renderPass.renderPass = d_renderPass;
    renderPass.framebuffer = d_framebuffer;
    renderPass.renderArea.extent = { Width, Height };
    renderPass.clearValueCount = 1;
    renderPass.pClearValues = &black;
    vkCmdBeginRenderPass(frame.d_commandBuffer, &renderPass, VK_SUBPASS_CONTENTS_INLINE);
    d_isPictureStarted = true;
}

void HeadlessContext::submit()
{
    if (!d_isPictureStarted)
        return;

    const Frame& frame = d_frames[d_frameIndex];
    vkCmdEndRenderPass(frame.d_commandBuffer);

    VkBufferImageCopy copy{};
    copy.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
    copy.imageExtent = { Width, Height, 1 };
    vkCmdCopyImageToBuffer(frame.d_commandBuffer, d_target.d_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d_buffer, 1, &copy);
    auto barrier = makeInfo<VkMemoryBarrier>(VK_STRUCTURE_TYPE_MEMORY_BARRIER);
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(frame.d_commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
        0, 1, &barrier, 0, nullptr, 0, nullptr);

    CHECK(vkEndCommandBuffer(frame.d_commandBuffer));
    auto info = makeInfo<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
    info.commandBufferCount = 1;
    info.pCommandBuffers = &frame.d_commandBuffer;
    CHECK(vkQueueSubmit(d_queue, 1, &info, frame.d_fence));
    d_frameIndex = (d_frameIndex + 1) % d_frames.size();
    d_isPictureStarted = false;
}

std::vector<unsigned char> HeadlessContext::finishPicture()
{
    const VkFence fence = d_frames[d_frameIndex].d_fence;
    submit();
    CHECK(vkWaitForFences(d_device, 1, &fence, VK_TRUE, UINT64_MAX));
    return std::vector<unsigned char>(d_pixels, d_pixels + PixelsSize);
}

VKAPI_ATTR VkBool32 VKAPI_CALL HeadlessContext::onMessage(VkDebugUtilsMessageSeverityFlagBitsEXT,
    VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* message, void* context)
{
    ++static_cast<HeadlessContext*>(context)->d_errorCount;
    std::cout << "Vulkan: " << message->pMessage << std::endl;
    return VK_FALSE;
}
