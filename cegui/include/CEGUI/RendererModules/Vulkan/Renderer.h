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
#ifndef _CEGUIVulkanRenderer_h_
#define _CEGUIVulkanRenderer_h_

#include "CEGUI/Renderer.h"
#include "CEGUI/Sizef.h"
#include "CEGUI/String.h"

#ifndef VK_NO_PROTOTYPES
#   define VK_NO_PROTOTYPES
#endif
#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#if (defined( __WIN32__ ) || defined( _WIN32 )) && !defined(CEGUI_STATIC)
#   ifdef CEGUIVULKANRENDERER_EXPORTS
#       define VULKAN_GUIRENDERER_API __declspec(dllexport)
#   else
#       define VULKAN_GUIRENDERER_API __declspec(dllimport)
#   endif
#else
#   define VULKAN_GUIRENDERER_API
#endif

#if defined(_MSC_VER)
#   pragma warning(push)
#   pragma warning(disable : 4251)
#endif

namespace CEGUI
{
class VulkanDevice;
class VulkanShaderWrapper;
class VulkanTexture;
class VulkanTextureTarget;
class VulkanViewportTarget;

//! Vulkan objects of the application, which should exist longer than the VulkanRenderer that uses them
struct VulkanSettings
{
    //! Function of the Vulkan library that finds all other functions, for example from glfwGetInstanceProcAddress()
    PFN_vkGetInstanceProcAddr d_getInstanceProcAddr = nullptr;
    //! Instance with Vulkan 1.1 or newer
    VkInstance d_instance = VK_NULL_HANDLE;
    VkPhysicalDevice d_physicalDevice = VK_NULL_HANDLE;
    VkDevice d_device = VK_NULL_HANDLE;
    //! Graphics queue that executes the command buffers of the application
    VkQueue d_queue = VK_NULL_HANDLE;
    uint32_t d_queueFamily = 0;
    //! Render pass in which CEGUI is drawn, or a compatible one. Its colours should not be sRGB, otherwise CEGUI is too bright.
    VkRenderPass d_renderPass = VK_NULL_HANDLE;
    uint32_t d_subpass = 0;
    VkSampleCountFlagBits d_sampleCount = VK_SAMPLE_COUNT_1_BIT;
    //! Number of frames that the application prepares before it waits for the graphics card
    uint32_t d_framesInFlight = 2;
    //! Optional, makes the creation of the pipelines faster
    VkPipelineCache d_pipelineCache = VK_NULL_HANDLE;
};

/*!
\brief
    Renderer for Vulkan 1.1 or newer, which draws into a render pass of the application.

    Every frame needs these steps:
    - Wait until the graphics card has finished the last frame with the same index, which is the usual fence.
    - Begin a command buffer and give it to beginFrame().
    - Begin the render pass of VulkanSettings and call System::renderAllGUIContexts().
    - Submit the command buffer to the queue of VulkanSettings.

    endRendering() submits an own command buffer with new textures and the windows that are drawn into textures. It is called by
    System::renderAllGUIContexts(), so this command buffer is always executed before that of the application.

    The renderer changes the pipeline, the viewport, the scissor and other state of the command buffer. Like Vulkan itself it
    should not be used by several threads at the same time.

    Polygon fill rules, custom shaders and compressed textures are not supported.
*/
class VULKAN_GUIRENDERER_API VulkanRenderer : public Renderer
{
public:
    //! Creates the renderer, a DefaultResourceProvider and the System.
    static VulkanRenderer& bootstrapSystem(const VulkanSettings& settings, const Sizef& displaySize, const int abi = CEGUI_VERSION_ABI);
    //! Destroys the objects that bootstrapSystem() has created.
    static void destroySystem();

    static VulkanRenderer& create(const VulkanSettings& settings, const Sizef& displaySize, const int abi = CEGUI_VERSION_ABI);
    //! Waits until the graphics card has finished and destroys the renderer.
    static void destroy(VulkanRenderer& renderer);

    /*!
    \brief
        Starts a new frame, should be called before CEGUI is drawn.

    \param commandBuffer
        Command buffer in the recording state, in which the following calls of beginRendering() and endRendering() draw.

    \param frameIndex
        Index that is lower than VulkanSettings::d_framesInFlight. The graphics card should have finished the last frame with this
        index.
    */
    void beginFrame(VkCommandBuffer commandBuffer, uint32_t frameIndex);

    using Renderer::createGeometryBufferColoured;
    using Renderer::createGeometryBufferTextured;
    using Renderer::createTexture;

    /*!
    \brief
        Creates a texture from an image of the application, for example to show a 3D scene in a window.

    \param view
        View that should exist until the texture is destroyed and its last frame is finished. The image should be in the layout
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL when CEGUI is drawn.
    */
    Texture& createTexture(const String& name, VkImageView view, const Sizef& size);

    // Implementation of Renderer
    RenderTarget& getDefaultRenderTarget() override;
    RefCounted<RenderMaterial> createRenderMaterial(const DefaultShaderType shaderType) const override;
    GeometryBuffer& createGeometryBufferTextured(RefCounted<RenderMaterial> renderMaterial) override;
    GeometryBuffer& createGeometryBufferColoured(RefCounted<RenderMaterial> renderMaterial) override;
    bool isCurveTextSupported() const override { return true; }
    TextureTarget* createTextureTarget(bool addStencilBuffer) override;
    void destroyTextureTarget(TextureTarget* target) override;
    void destroyAllTextureTargets() override;
    RenderTarget* createViewportTarget(const Rectf& area) override;
    Texture& createTexture(const String& name) override;
    Texture& createTexture(const String& name, const String& filename, const String& resourceGroup) override;
    Texture& createTexture(const String& name, const Sizef& size) override;
    void destroyTexture(Texture& texture) override;
    void destroyTexture(const String& name) override;
    void destroyAllTextures() override;
    Texture& getTexture(const String& name) const override;
    bool isTextureDefined(const String& name) const override;
    void beginRendering() override;
    void endRendering() override;
    void setDisplaySize(const Sizef& size) override;
    const Sizef& getDisplaySize() const override { return d_displaySize; }
    unsigned int getMaxTextureSize() const override;
    const String& getIdentifierString() const override { return d_identifier; }
    bool isTexCoordSystemFlipped() const override { return false; }

    //! Returns the internal access to Vulkan, which only the renderer module can use.
    VulkanDevice& getDevice() { return *d_device; }

protected:
    VulkanRenderer(const VulkanSettings& settings, const Sizef& displaySize);
    ~VulkanRenderer() override;

    VulkanTexture& addTexture(std::unique_ptr<VulkanTexture> texture);
    void throwIfNameExists(const String& name) const;

    //! Declared first because the other objects need it until they are destroyed
    std::unique_ptr<VulkanDevice> d_device;
    //! One for each DefaultShaderType
    std::vector<std::unique_ptr<VulkanShaderWrapper>> d_shaders;
    std::unordered_map<String, std::unique_ptr<VulkanTexture>> d_textures;
    std::vector<std::unique_ptr<VulkanTextureTarget>> d_textureTargets;
    std::unique_ptr<VulkanViewportTarget> d_defaultTarget;
    Sizef d_displaySize;
    String d_identifier;
};

}

#if defined(_MSC_VER)
#   pragma warning(pop)
#endif

#endif
