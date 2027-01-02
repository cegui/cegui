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
#include <vulkan/vulkan.h>

#include <CEGUI/RendererModules/Vulkan/Renderer.h>

#include <SDL3/SDL_main.h>
#include <SDL3/SDL_vulkan.h>

#include "SDL3Common.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static void check(VkResult result, const char* action)
{
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string("Vulkan could not ") + action + ", error " + std::to_string(static_cast<int>(result)));
}

static void checkSDL(bool result)
{
    if (!result)
        throw std::runtime_error(std::string("SDL: ") + SDL_GetError());
}

//! Window with a Vulkan device and the images that are shown in the window
class VulkanWindow
{
public:
    VulkanWindow();
    ~VulkanWindow();
    VulkanWindow(const VulkanWindow&) = delete;
    VulkanWindow& operator=(const VulkanWindow&) = delete;

    CEGUI::VulkanSettings getSettings() const;
    CEGUI::Sizef getSize() const;
    //! Draws CEGUI and shows the picture.
    void draw(CEGUI::VulkanRenderer& renderer);

private:
    //! Objects that can be used again when the graphics card has finished the frame
    struct Frame
    {
        VkCommandBuffer d_commandBuffer = VK_NULL_HANDLE;
        VkFence d_isFinished = VK_NULL_HANDLE;
        VkSemaphore d_isImageAvailable = VK_NULL_HANDLE;
    };

    //! Image of the swapchain
    struct Image
    {
        VkImageView d_view = VK_NULL_HANDLE;
        VkFramebuffer d_framebuffer = VK_NULL_HANDLE;
        VkSemaphore d_isDrawn = VK_NULL_HANDLE;
    };

    void createInstance();
    void selectQueue();
    void createDevice();
    void createFrames();
    void selectFormat();
    void createRenderPass();
    //! Creates the images in the size of the window, returns false if the window is minimised.
    bool createSwapchain();
    void destroyImages();

    SDL_Window* d_window = nullptr;
    VkInstance d_instance = VK_NULL_HANDLE;
    VkSurfaceKHR d_surface = VK_NULL_HANDLE;
    VkPhysicalDevice d_physicalDevice = VK_NULL_HANDLE;
    uint32_t d_queueFamily = 0;
    VkDevice d_device = VK_NULL_HANDLE;
    VkQueue d_queue = VK_NULL_HANDLE;
    VkCommandPool d_commandPool = VK_NULL_HANDLE;
    VkSurfaceFormatKHR d_format{};
    VkRenderPass d_renderPass = VK_NULL_HANDLE;
    VkSwapchainKHR d_swapchain = VK_NULL_HANDLE;
    VkExtent2D d_extent{};
    bool d_isSwapchainOutdated = true;
    std::vector<Image> d_images;
    std::array<Frame, 2> d_frames;
    uint32_t d_frameIndex = 0;
};

VulkanWindow::VulkanWindow()
{
    checkSDL(SDL_Init(SDL_INIT_VIDEO));
    d_window = SDL_CreateWindow("CEGUI + SDL3 + Vulkan window", 800, 600, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    checkSDL(d_window != nullptr);

    createInstance();
    checkSDL(SDL_Vulkan_CreateSurface(d_window, d_instance, nullptr, &d_surface));
    selectQueue();
    createDevice();
    createFrames();
    selectFormat();
    createRenderPass();

    // CEGUI draws the mouse cursor
    SDL_HideCursor();

    // SDL3 only sends text input events after this call
    SDL_StartTextInput(d_window);
}

VulkanWindow::~VulkanWindow()
{
    vkDeviceWaitIdle(d_device);
    destroyImages();
    vkDestroySwapchainKHR(d_device, d_swapchain, nullptr);
    vkDestroyRenderPass(d_device, d_renderPass, nullptr);
    for (const Frame& frame : d_frames)
    {
        vkDestroyFence(d_device, frame.d_isFinished, nullptr);
        vkDestroySemaphore(d_device, frame.d_isImageAvailable, nullptr);
    }
    vkDestroyCommandPool(d_device, d_commandPool, nullptr);
    vkDestroyDevice(d_device, nullptr);
    SDL_Vulkan_DestroySurface(d_instance, d_surface, nullptr);
    vkDestroyInstance(d_instance, nullptr);
    SDL_DestroyWindow(d_window);
    SDL_Quit();
}

CEGUI::VulkanSettings VulkanWindow::getSettings() const
{
    CEGUI::VulkanSettings settings;
    settings.d_getInstanceProcAddr = &vkGetInstanceProcAddr;
    settings.d_instance = d_instance;
    settings.d_physicalDevice = d_physicalDevice;
    settings.d_device = d_device;
    settings.d_queue = d_queue;
    settings.d_queueFamily = d_queueFamily;
    settings.d_renderPass = d_renderPass;
    settings.d_framesInFlight = static_cast<uint32_t>(d_frames.size());
    return settings;
}

CEGUI::Sizef VulkanWindow::getSize() const
{
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(d_window, &width, &height);
    return CEGUI::Sizef(static_cast<float>(width), static_cast<float>(height));
}

void VulkanWindow::createInstance()
{
    VkApplicationInfo application{};
    application.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    application.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &application;
    info.ppEnabledExtensionNames = SDL_Vulkan_GetInstanceExtensions(&info.enabledExtensionCount);
    check(vkCreateInstance(&info, nullptr, &d_instance), "create an instance");
}

void VulkanWindow::selectQueue()
{
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(d_instance, &deviceCount, nullptr);
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(d_instance, &deviceCount, devices.data());

    for (const VkPhysicalDevice device : devices)
    {
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(device, &properties);
        if (properties.apiVersion < VK_API_VERSION_1_1)
            continue;

        uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, families.data());
        for (uint32_t i = 0; i < familyCount; ++i)
        {
            VkBool32 canPresent = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, d_surface, &canPresent);
            if (canPresent && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
            {
                d_physicalDevice = device;
                d_queueFamily = i;
                return;
            }
        }
    }
    throw std::runtime_error("No graphics card with Vulkan 1.1 can draw into the window");
}

void VulkanWindow::createDevice()
{
    const float priority = 1.f;
    VkDeviceQueueCreateInfo queue{};
    queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue.queueFamilyIndex = d_queueFamily;
    queue.queueCount = 1;
    queue.pQueuePriorities = &priority;

    const char* const extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    VkDeviceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.queueCreateInfoCount = 1;
    info.pQueueCreateInfos = &queue;
    info.enabledExtensionCount = 1;
    info.ppEnabledExtensionNames = &extension;
    check(vkCreateDevice(d_physicalDevice, &info, nullptr, &d_device), "create a device");
    vkGetDeviceQueue(d_device, d_queueFamily, 0, &d_queue);
}

void VulkanWindow::createFrames()
{
    VkCommandPoolCreateInfo pool{};
    pool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.queueFamilyIndex = d_queueFamily;
    check(vkCreateCommandPool(d_device, &pool, nullptr, &d_commandPool), "create a command pool");

    VkCommandBufferAllocateInfo commands{};
    commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    commands.commandPool = d_commandPool;
    commands.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    commands.commandBufferCount = 1;
    VkFenceCreateInfo fence{};
    fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkSemaphoreCreateInfo semaphore{};
    semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    for (Frame& frame : d_frames)
    {
        check(vkAllocateCommandBuffers(d_device, &commands, &frame.d_commandBuffer), "create a command buffer");
        check(vkCreateFence(d_device, &fence, nullptr, &frame.d_isFinished), "create a fence");
        check(vkCreateSemaphore(d_device, &semaphore, nullptr, &frame.d_isImageAvailable), "create a semaphore");
    }
}

void VulkanWindow::selectFormat()
{
    uint32_t count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(d_physicalDevice, d_surface, &count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(d_physicalDevice, d_surface, &count, formats.data());

    // The colours of CEGUI are too bright in the SRGB formats
    const auto format = std::find_if(formats.begin(), formats.end(), [](const VkSurfaceFormatKHR& candidate)
        { return candidate.format == VK_FORMAT_B8G8R8A8_UNORM || candidate.format == VK_FORMAT_R8G8B8A8_UNORM; });
    if (format == formats.end())
        throw std::runtime_error("The window has no usable colour format");
    d_format = *format;
}

void VulkanWindow::createRenderPass()
{
    VkAttachmentDescription attachment{};
    attachment.format = d_format.format;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    const VkAttachmentReference reference{ 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &reference;

    // Wait until the image is available before its layout is changed
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 1;
    info.pAttachments = &attachment;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = 1;
    info.pDependencies = &dependency;
    check(vkCreateRenderPass(d_device, &info, nullptr, &d_renderPass), "create a render pass");
}

bool VulkanWindow::createSwapchain()
{
    VkSurfaceCapabilitiesKHR capabilities;
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(d_physicalDevice, d_surface, &capabilities), "get the size of the window");
    VkExtent2D extent = capabilities.currentExtent;
    if (extent.width == UINT32_MAX)
    {
        // The size of the swapchain decides the size of the window, for example on Wayland
        const CEGUI::Sizef size = getSize();
        extent.width = std::clamp(static_cast<uint32_t>(size.d_width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        extent.height = std::clamp(static_cast<uint32_t>(size.d_height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }
    if (extent.width == 0 || extent.height == 0)
        return false;

    vkDeviceWaitIdle(d_device);
    destroyImages();

    const VkSwapchainKHR oldSwapchain = d_swapchain;
    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = d_surface;
    info.minImageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount != 0)
        info.minImageCount = std::min(info.minImageCount, capabilities.maxImageCount);
    info.imageFormat = d_format.format;
    info.imageColorSpace = d_format.colorSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.preTransform = capabilities.currentTransform;
    info.compositeAlpha = (capabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) ?
        VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    info.clipped = VK_TRUE;
    info.oldSwapchain = oldSwapchain;
    check(vkCreateSwapchainKHR(d_device, &info, nullptr, &d_swapchain), "create a swapchain");
    vkDestroySwapchainKHR(d_device, oldSwapchain, nullptr);
    d_extent = extent;

    uint32_t count = 0;
    vkGetSwapchainImagesKHR(d_device, d_swapchain, &count, nullptr);
    std::vector<VkImage> images(count);
    vkGetSwapchainImagesKHR(d_device, d_swapchain, &count, images.data());
    for (const VkImage image : images)
    {
        Image& added = d_images.emplace_back();
        VkImageViewCreateInfo view{};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = d_format.format;
        view.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        check(vkCreateImageView(d_device, &view, nullptr, &added.d_view), "create an image view");

        VkFramebufferCreateInfo framebuffer{};
        framebuffer.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebuffer.renderPass = d_renderPass;
        framebuffer.attachmentCount = 1;
        framebuffer.pAttachments = &added.d_view;
        framebuffer.width = extent.width;
        framebuffer.height = extent.height;
        framebuffer.layers = 1;
        check(vkCreateFramebuffer(d_device, &framebuffer, nullptr, &added.d_framebuffer), "create a framebuffer");

        VkSemaphoreCreateInfo semaphore{};
        semaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        check(vkCreateSemaphore(d_device, &semaphore, nullptr, &added.d_isDrawn), "create a semaphore");
    }
    d_isSwapchainOutdated = false;
    return true;
}

void VulkanWindow::destroyImages()
{
    for (const Image& image : d_images)
    {
        vkDestroySemaphore(d_device, image.d_isDrawn, nullptr);
        vkDestroyFramebuffer(d_device, image.d_framebuffer, nullptr);
        vkDestroyImageView(d_device, image.d_view, nullptr);
    }
    d_images.clear();
}

void VulkanWindow::draw(CEGUI::VulkanRenderer& renderer)
{
    if (d_isSwapchainOutdated && !createSwapchain())
    {
        SDL_Delay(20);
        return;
    }

    const Frame& frame = d_frames[d_frameIndex];
    check(vkWaitForFences(d_device, 1, &frame.d_isFinished, VK_TRUE, UINT64_MAX), "wait for a frame");

    uint32_t imageIndex = 0;
    const VkResult acquired = vkAcquireNextImageKHR(d_device, d_swapchain, UINT64_MAX, frame.d_isImageAvailable, VK_NULL_HANDLE, &imageIndex);
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR)
    {
        d_isSwapchainOutdated = true;
        return;
    }
    if (acquired != VK_SUBOPTIMAL_KHR)
        check(acquired, "get an image of the window");
    const Image& image = d_images[imageIndex];
    check(vkResetFences(d_device, 1, &frame.d_isFinished), "reset a fence");

    VkCommandBufferBeginInfo commands{};
    commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    commands.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(frame.d_commandBuffer, &commands), "begin a command buffer");
    renderer.beginFrame(frame.d_commandBuffer, d_frameIndex);

    const VkClearValue black{};
    VkRenderPassBeginInfo renderPass{};
    renderPass.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPass.renderPass = d_renderPass;
    renderPass.framebuffer = image.d_framebuffer;
    renderPass.renderArea.extent = d_extent;
    renderPass.clearValueCount = 1;
    renderPass.pClearValues = &black;
    vkCmdBeginRenderPass(frame.d_commandBuffer, &renderPass, VK_SUBPASS_CONTENTS_INLINE);

    // Draw the scene of your application here

    CEGUI::System::getSingleton().renderAllGUIContexts();

    vkCmdEndRenderPass(frame.d_commandBuffer);
    check(vkEndCommandBuffer(frame.d_commandBuffer), "end a command buffer");

    const VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &frame.d_isImageAvailable;
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &frame.d_commandBuffer;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &image.d_isDrawn;
    check(vkQueueSubmit(d_queue, 1, &submit, frame.d_isFinished), "submit a command buffer");

    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &image.d_isDrawn;
    present.swapchainCount = 1;
    present.pSwapchains = &d_swapchain;
    present.pImageIndices = &imageIndex;
    const VkResult presented = vkQueuePresentKHR(d_queue, &present);
    if (presented == VK_ERROR_OUT_OF_DATE_KHR || presented == VK_SUBOPTIMAL_KHR)
        d_isSwapchainOutdated = true;
    else
        check(presented, "show a picture");

    d_frameIndex = (d_frameIndex + 1) % static_cast<uint32_t>(d_frames.size());
}

static void runMainLoop(VulkanWindow& window, CEGUI::VulkanRenderer& renderer)
{
    CEGUI::System& system = CEGUI::System::getSingleton();
    Uint64 lastTime = SDL_GetTicks();
    while (true)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (!handleEvent(event))
                return;
        }

        // inject time pulses
        const Uint64 time = SDL_GetTicks();
        const float elapsed = static_cast<float>(time - lastTime) / 1000.f;
        lastTime = time;
        system.injectTimePulse(elapsed);
        guiContext->injectTimePulse(elapsed);

        window.draw(renderer);
    }
}

int main(int /*argc*/, char* /*argv*/[])
{
    try
    {
        VulkanWindow window;
        CEGUI::VulkanRenderer& renderer = CEGUI::VulkanRenderer::create(window.getSettings(), window.getSize());
        initCEGUI(renderer);
        initWindows();
        runMainLoop(window, renderer);
        CEGUI::System::destroy(); // destroys the GUI context as well
        CEGUI::VulkanRenderer::destroy(renderer);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        return 1;
    }
    return 0;
}
