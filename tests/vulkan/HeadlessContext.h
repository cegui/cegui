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
#pragma once
#include "renderer/RendererTestContext.h"

#include "CEGUI/RendererModules/Vulkan/Renderer.h"

#include <array>

#define CEGUI_TEST_VULKAN_FUNCTIONS(X) \
    X(vkAllocateCommandBuffers) X(vkAllocateMemory) X(vkBeginCommandBuffer) X(vkBindBufferMemory) X(vkBindImageMemory) \
    X(vkCmdBeginRenderPass) X(vkCmdClearColorImage) X(vkCmdCopyImageToBuffer) X(vkCmdEndRenderPass) X(vkCmdPipelineBarrier) X(vkCreateBuffer) \
    X(vkCreateCommandPool) X(vkCreateDebugUtilsMessengerEXT) X(vkCreateDevice) X(vkCreateFence) X(vkCreateFramebuffer) \
    X(vkCreateImage) X(vkCreateImageView) X(vkCreateRenderPass) X(vkDestroyBuffer) X(vkDestroyCommandPool) \
    X(vkDestroyDebugUtilsMessengerEXT) X(vkDestroyDevice) X(vkDestroyFence) X(vkDestroyFramebuffer) X(vkDestroyImage) \
    X(vkDestroyImageView) X(vkDestroyInstance) X(vkDestroyRenderPass) X(vkEndCommandBuffer) X(vkEnumeratePhysicalDevices) \
    X(vkFreeMemory) X(vkGetBufferMemoryRequirements) X(vkGetDeviceQueue) X(vkGetImageMemoryRequirements) \
    X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkMapMemory) X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkResetFences) X(vkWaitForFences)

//! Vulkan device without a window, which reports the errors of the validation layer
class HeadlessContext : public RendererTestContext
{
public:
    HeadlessContext();
    ~HeadlessContext() override;

    bool isValid() const override { return d_renderPass != VK_NULL_HANDLE; }
    CEGUI::Renderer& createRenderer() override;
    void destroyRenderer() override;
    void beginPicture() override;
    std::vector<unsigned char> finishPicture() override;

    //! Creates an image with one colour, like an application that draws a scene into it.
    VkImageView createSceneImage(const VkClearColorValue& colour);

private:
    struct Image
    {
        VkImage d_image = VK_NULL_HANDLE;
        VkDeviceMemory d_memory = VK_NULL_HANDLE;
        VkImageView d_view = VK_NULL_HANDLE;
    };

    //! Commands of a picture, which can still be executed while the next picture is prepared
    struct Frame
    {
        VkCommandBuffer d_commandBuffer = VK_NULL_HANDLE;
        VkFence d_fence = VK_NULL_HANDLE;
    };

    bool createInstance();
    bool createDevice();
    void createTarget();
    Image createImage(const VkExtent3D& size, VkImageUsageFlags usage);
    void destroyImage(Image& image);
    VkDeviceMemory allocate(const VkMemoryRequirements& requirements, VkMemoryPropertyFlags properties);
    //! Submits the current picture if there is one.
    void submit();
    static VKAPI_ATTR VkBool32 VKAPI_CALL onMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
        VkDebugUtilsMessageTypeFlagsEXT types, const VkDebugUtilsMessengerCallbackDataEXT* message, void* context);

#define CEGUI_TEST_VULKAN_DECLARE(name) PFN_##name name = nullptr;
    CEGUI_TEST_VULKAN_FUNCTIONS(CEGUI_TEST_VULKAN_DECLARE)
#undef CEGUI_TEST_VULKAN_DECLARE

    CEGUI::VulkanRenderer* d_renderer = nullptr;
    VkInstance d_instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT d_messenger = VK_NULL_HANDLE;
    VkPhysicalDevice d_physicalDevice = VK_NULL_HANDLE;
    VkDevice d_device = VK_NULL_HANDLE;
    VkQueue d_queue = VK_NULL_HANDLE;
    std::uint32_t d_queueFamily = 0;
    VkCommandPool d_commandPool = VK_NULL_HANDLE;
    VkRenderPass d_renderPass = VK_NULL_HANDLE;
    Image d_target;
    Image d_scene;
    VkFramebuffer d_framebuffer = VK_NULL_HANDLE;
    //! Receives the pixels of the image
    VkBuffer d_buffer = VK_NULL_HANDLE;
    VkDeviceMemory d_bufferMemory = VK_NULL_HANDLE;
    const unsigned char* d_pixels = nullptr;
    std::array<Frame, 2> d_frames;
    size_t d_frameIndex = 0;
    bool d_isPictureStarted = false;
};
