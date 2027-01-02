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
#ifndef _CEGUIVulkanDevice_h_
#define _CEGUIVulkanDevice_h_

#include "CEGUI/RendererModules/Vulkan/Renderer.h"
#include "CEGUI/Rectf.h"

#include <array>
#include <cstddef>

#include <glm/glm.hpp>

//! All functions of a device that are needed
#define CEGUI_VULKAN_DEVICE_FUNCTIONS(X) \
    X(vkAllocateCommandBuffers) X(vkAllocateDescriptorSets) X(vkAllocateMemory) X(vkBeginCommandBuffer) X(vkBindBufferMemory) \
    X(vkBindImageMemory) X(vkCmdBeginRenderPass) X(vkCmdBindDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) \
    X(vkCmdClearAttachments) X(vkCmdClearColorImage) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdDraw) \
    X(vkCmdEndRenderPass) X(vkCmdPipelineBarrier) X(vkCmdPushConstants) X(vkCmdSetScissor) X(vkCmdSetViewport) X(vkCreateBuffer) \
    X(vkCreateCommandPool) X(vkCreateDescriptorPool) X(vkCreateDescriptorSetLayout) X(vkCreateFramebuffer) \
    X(vkCreateGraphicsPipelines) X(vkCreateImage) X(vkCreateImageView) X(vkCreatePipelineLayout) X(vkCreateRenderPass) \
    X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyBuffer) X(vkDestroyCommandPool) X(vkDestroyDescriptorPool) \
    X(vkDestroyDescriptorSetLayout) X(vkDestroyFramebuffer) X(vkDestroyImage) X(vkDestroyImageView) X(vkDestroyPipeline) \
    X(vkDestroyPipelineLayout) X(vkDestroyRenderPass) X(vkDestroySampler) X(vkDestroyShaderModule) X(vkDeviceWaitIdle) \
    X(vkEndCommandBuffer) X(vkFreeDescriptorSets) X(vkFreeMemory) X(vkGetBufferMemoryRequirements) X(vkGetImageMemoryRequirements) \
    X(vkMapMemory) X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkUpdateDescriptorSets)

namespace CEGUI
{

struct VulkanFunctions
{
#define CEGUI_VULKAN_DECLARE(name) PFN_##name name = nullptr;
    CEGUI_VULKAN_DEVICE_FUNCTIONS(CEGUI_VULKAN_DECLARE)
#undef CEGUI_VULKAN_DECLARE
};

//! Vulkan objects that are destroyed together, unused ones are null
struct VulkanResources
{
    VkDescriptorSet d_descriptorSet = VK_NULL_HANDLE;
    VkDescriptorPool d_descriptorPool = VK_NULL_HANDLE;
    VkFramebuffer d_framebuffer = VK_NULL_HANDLE;
    VkImageView d_view = VK_NULL_HANDLE;
    VkImage d_image = VK_NULL_HANDLE;
    VkBuffer d_buffer = VK_NULL_HANDLE;
    VkDeviceMemory d_memory = VK_NULL_HANDLE;
};

//! Target of the following draw calls
struct VulkanDrawTarget
{
    //! Framebuffer of a texture, null for the render pass of the application
    VkFramebuffer d_framebuffer = VK_NULL_HANDLE;
    //! Size of the texture of d_framebuffer
    VkExtent2D d_framebufferSize{};
    //! Area in pixels
    Rectf d_viewport;
};

//! Everything that is needed to draw a GeometryBuffer
struct VulkanDrawCall
{
    DefaultShaderType d_shader;
    BlendMode d_blendMode;
    //! Visible area in pixels of the render target
    Rectf d_clipArea;
    const glm::mat4* d_matrix;
    float d_alpha;
    //! The main texture and the texture with the bands of CurveText, null if the shader does not need it
    std::array<VkDescriptorSet, 2> d_textures;
    const std::vector<float>* d_vertexData;
    uint32_t d_vertexCount;
};

//! Owns the Vulkan objects that are shared by the textures and the render targets, and records the command buffers.
class VulkanDevice
{
public:
    static constexpr VkFormat TargetFormat = VK_FORMAT_R8G8B8A8_UNORM;

    explicit VulkanDevice(const VulkanSettings& settings);
    ~VulkanDevice();
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    void beginFrame(VkCommandBuffer commandBuffer, uint32_t frameIndex);
    //! Throws an exception if beginFrame() was not called, and forgets the state of the command buffer.
    void beginRendering();
    //! Submits everything that was recorded for textures.
    void submit();
    void setTarget(const VulkanDrawTarget& target) { d_target = target; }
    const VulkanDrawTarget& getTarget() const { return d_target; }
    //! Draws into the target of setTarget().
    void draw(const VulkanDrawCall& drawCall);

    //! Creates an image that shaders can use, all its pixels are zero.
    VulkanResources createImage(VkFormat format, const VkExtent2D& size, bool isTarget);
    //! Creates only the descriptor set for a view of the application.
    VulkanResources createDescriptorSet(VkImageView view, bool isInterpolated);
    //! Replaces a part of an image.
    void writeImage(VkImage image, const VkRect2D& area, const void* data, size_t size);
    //! Waits for the graphics card and copies all pixels.
    void readImage(VkImage image, const VkExtent2D& size, void* data, size_t dataSize);
    //! Makes a texture of createImage() transparent.
    void clearTarget(VkFramebuffer framebuffer, const VkExtent2D& size);
    //! Destroys the objects as soon as no frame uses them, and resets the parameter.
    void destroyLater(VulkanResources& resources);

    uint32_t getMaxImageSize() const { return d_properties.limits.maxImageDimension2D; }
    const char* getDeviceName() const { return d_properties.deviceName; }

private:
    //! Memory for data that is used once by the graphics card
    class StreamBuffer
    {
    public:
        struct Range
        {
            VkBuffer d_buffer;
            VkDeviceSize d_offset;
            void* d_data;
        };

        //! Returns unused memory whose offset is a multiple of the alignment.
        Range allocate(VulkanDevice& device, VkDeviceSize size, VkDeviceSize alignment);
        //! Makes the memory usable again and keeps only the last, which is the largest buffer.
        void reset(VulkanDevice& device);
        void destroy(VulkanDevice& device);

    private:
        struct Buffer
        {
            VulkanResources d_resources;
            VkDeviceSize d_size = 0;
            void* d_data = nullptr;
        };

        std::vector<Buffer> d_buffers;
        //! End of the used memory in the last buffer
        VkDeviceSize d_used = 0;
    };

    //! Command buffers that are submitted together
    struct Batch
    {
        //! Writes textures, is executed first
        VkCommandBuffer d_uploads = VK_NULL_HANDLE;
        //! Draws into textures
        VkCommandBuffer d_targets = VK_NULL_HANDLE;
        bool d_hasUploads = false;
        bool d_hasTargets = false;
        //! Pixels for d_uploads and vertices for d_targets
        StreamBuffer d_data;
    };

    //! Objects that are in use until the application calls beginFrame() with the same index again
    struct Frame
    {
        std::vector<std::unique_ptr<Batch>> d_batches;
        std::vector<VulkanResources> d_garbage;
        //! Vertices for the command buffer of the application
        StreamBuffer d_vertices;
    };

    //! State of a command buffer, to skip calls that change nothing
    struct DrawState
    {
        VkCommandBuffer d_commandBuffer = VK_NULL_HANDLE;
        VkPipeline d_pipeline = VK_NULL_HANDLE;
        VkBuffer d_vertexBuffer = VK_NULL_HANDLE;
        std::array<VkDescriptorSet, 2> d_textures{};
        Rectf d_viewport;
        VkRect2D d_scissor{};
    };

    struct ImageBarrier;

    static void check(VkResult result, const char* action);
    void loadFunctions();
    void createLayouts();
    void createTargetRenderPass();
    VkSampler createSampler(VkFilter filter);
    VkShaderModule createShader(const std::uint32_t* code, size_t size);
    VkPipeline getPipeline(DefaultShaderType shader, BlendMode blendMode, bool isTarget);
    VkPipeline createPipeline(DefaultShaderType shader, BlendMode blendMode, bool isTarget);

    void allocateMemory(const VkMemoryRequirements& requirements, VkMemoryPropertyFlags properties, VkDeviceMemory& memory);
    void createDescriptorSet(VkImageView view, bool isInterpolated, VulkanResources& resources);
    //! Destroys the objects immediately.
    void destroyNow(VulkanResources& resources);

    Batch& getBatch();
    VkCommandBuffer getUploadCommands();
    VkCommandBuffer getTargetCommands();
    void beginCommands(VkCommandBuffer commandBuffer);
    //! Submits the current batch and returns it, nullptr if it is empty.
    std::unique_ptr<Batch> submitBatch();
    void recycle(std::unique_ptr<Batch> batch);
    void addBarrier(VkCommandBuffer commandBuffer, VkImage image, const ImageBarrier& barrier);
    //! Begins the render pass of a texture if it is not the current one.
    void beginTarget(VkFramebuffer framebuffer, const VkExtent2D& size);
    void endTarget();

    const VulkanSettings d_settings;
    VulkanFunctions vk;
    VkPhysicalDeviceProperties d_properties{};
    VkPhysicalDeviceMemoryProperties d_memoryProperties{};

    VkCommandPool d_commandPool = VK_NULL_HANDLE;
    VkDescriptorSetLayout d_textureLayout = VK_NULL_HANDLE;
    VkPipelineLayout d_pipelineLayout = VK_NULL_HANDLE;
    //! Render pass for textures, keeps their old pixels
    VkRenderPass d_targetRenderPass = VK_NULL_HANDLE;
    VkSampler d_linearSampler = VK_NULL_HANDLE;
    VkSampler d_nearestSampler = VK_NULL_HANDLE;
    std::vector<VkDescriptorPool> d_descriptorPools;
    //! Pipelines by shader, blend mode and whether they draw into a texture, null before they are used
    VkPipeline d_pipelines[static_cast<size_t>(DefaultShaderType::Count)][2][2]{};

    std::vector<Frame> d_frames;
    //! nullptr before the first frame
    Frame* d_currentFrame = nullptr;
    //! Batch that is not submitted yet, nullptr if nothing was recorded
    std::unique_ptr<Batch> d_batch;
    //! Finished batches that can be used again
    std::vector<std::unique_ptr<Batch>> d_freeBatches;
    //! Objects that were destroyed since the last call of submit(), because the current batch can use them
    std::vector<VulkanResources> d_garbage;
    VulkanDrawTarget d_target;
    //! State of the command buffer of the application
    DrawState d_applicationState;
    //! State of Batch::d_targets
    DrawState d_targetState;
    //! Framebuffer whose render pass is active in Batch::d_targets, otherwise null
    VkFramebuffer d_activeFramebuffer = VK_NULL_HANDLE;
};

}

#endif
