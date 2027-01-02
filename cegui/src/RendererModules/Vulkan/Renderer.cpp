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
#include "GeometryBuffer.h"
#include "RenderTarget.h"
#include "ShaderWrapper.h"

#include "CEGUI/DefaultResourceProvider.h"
#include "CEGUI/Exceptions.h"
#include "CEGUI/Logger.h"
#include "CEGUI/RenderMaterial.h"
#include "CEGUI/System.h"

#include <algorithm>

namespace CEGUI
{

//----------------------------------------------------------------------------//
VulkanRenderer::VulkanRenderer(const VulkanSettings& settings, const Sizef& displaySize) :
    d_device(std::make_unique<VulkanDevice>(settings)),
    d_displaySize(displaySize),
    d_identifier(String("CEGUI::VulkanRenderer - Official Vulkan 1.1 based renderer module, used with ") + d_device->getDeviceName())
{
    for (int i = 0; i < static_cast<int>(DefaultShaderType::Count); ++i)
        d_shaders.push_back(std::make_unique<VulkanShaderWrapper>(static_cast<DefaultShaderType>(i)));
    d_defaultTarget = std::make_unique<VulkanViewportTarget>(*this, Rectf(glm::vec2(0.f, 0.f), displaySize));
}

//----------------------------------------------------------------------------//
VulkanRenderer::~VulkanRenderer()
{
    destroyAllTextureTargets();
    destroyAllTextures();
    destroyAllGeometryBuffers();
}

//----------------------------------------------------------------------------//
VulkanRenderer& VulkanRenderer::bootstrapSystem(const VulkanSettings& settings, const Sizef& displaySize, const int abi)
{
    System::performVersionTest(CEGUI_VERSION_ABI, abi, CEGUI_FUNCTION_NAME);
    if (System::getSingletonPtr())
        throw InvalidRequestException("CEGUI::System object is already initialised.");

    VulkanRenderer& renderer = create(settings, displaySize);
    System::create(renderer, new DefaultResourceProvider());
    return renderer;
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroySystem()
{
    System* system = System::getSingletonPtr();
    if (!system)
        throw InvalidRequestException("CEGUI::System object is not created or was already destroyed.");

    auto* renderer = static_cast<VulkanRenderer*>(system->getRenderer());
    const std::unique_ptr<DefaultResourceProvider> resourceProvider(static_cast<DefaultResourceProvider*>(system->getResourceProvider()));
    System::destroy();
    destroy(*renderer);
}

//----------------------------------------------------------------------------//
VulkanRenderer& VulkanRenderer::create(const VulkanSettings& settings, const Sizef& displaySize, const int abi)
{
    System::performVersionTest(CEGUI_VERSION_ABI, abi, CEGUI_FUNCTION_NAME);
    return *new VulkanRenderer(settings, displaySize);
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroy(VulkanRenderer& renderer)
{
    delete &renderer;
}

//----------------------------------------------------------------------------//
void VulkanRenderer::beginFrame(VkCommandBuffer commandBuffer, uint32_t frameIndex)
{
    d_device->beginFrame(commandBuffer, frameIndex);
}

//----------------------------------------------------------------------------//
void VulkanRenderer::beginRendering()
{
    d_device->beginRendering();
}

//----------------------------------------------------------------------------//
void VulkanRenderer::endRendering()
{
    d_device->submit();
}

//----------------------------------------------------------------------------//
RenderTarget& VulkanRenderer::getDefaultRenderTarget()
{
    return *d_defaultTarget;
}

//----------------------------------------------------------------------------//
RefCounted<RenderMaterial> VulkanRenderer::createRenderMaterial(const DefaultShaderType shaderType) const
{
    return RefCounted<RenderMaterial>(new RenderMaterial(d_shaders.at(static_cast<size_t>(shaderType)).get()));
}

//----------------------------------------------------------------------------//
GeometryBuffer& VulkanRenderer::createGeometryBufferTextured(RefCounted<RenderMaterial> renderMaterial)
{
    auto* buffer = new VulkanGeometryBuffer(*this, renderMaterial);
    buffer->addVertexAttribute(VertexAttributeType::Position0);
    buffer->addVertexAttribute(VertexAttributeType::Colour0);
    buffer->addVertexAttribute(VertexAttributeType::TexCoord0);
    addGeometryBuffer(*buffer);
    return *buffer;
}

//----------------------------------------------------------------------------//
GeometryBuffer& VulkanRenderer::createGeometryBufferColoured(RefCounted<RenderMaterial> renderMaterial)
{
    auto* buffer = new VulkanGeometryBuffer(*this, renderMaterial);
    buffer->addVertexAttribute(VertexAttributeType::Position0);
    buffer->addVertexAttribute(VertexAttributeType::Colour0);
    addGeometryBuffer(*buffer);
    return *buffer;
}

//----------------------------------------------------------------------------//
RenderTarget* VulkanRenderer::createViewportTarget(const Rectf& area)
{
    return new VulkanViewportTarget(*this, area);
}

//----------------------------------------------------------------------------//
TextureTarget* VulkanRenderer::createTextureTarget(bool addStencilBuffer)
{
    static std::uint32_t number = 0;
    VulkanTexture& texture = addTexture(std::make_unique<VulkanTexture>(*d_device, "_vulkan_target_" + std::to_string(number++)));
    d_textureTargets.push_back(std::make_unique<VulkanTextureTarget>(*this, texture, addStencilBuffer));
    return d_textureTargets.back().get();
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroyTextureTarget(TextureTarget* target)
{
    const auto it = std::find_if(d_textureTargets.begin(), d_textureTargets.end(),
        [target](const auto& other) { return other.get() == target; });
    if (it != d_textureTargets.end())
        d_textureTargets.erase(it);
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroyAllTextureTargets()
{
    d_textureTargets.clear();
}

//----------------------------------------------------------------------------//
void VulkanRenderer::throwIfNameExists(const String& name) const
{
    if (isTextureDefined(name))
        throw AlreadyExistsException("[VulkanRenderer] Texture already exists: " + name);
}

//----------------------------------------------------------------------------//
VulkanTexture& VulkanRenderer::addTexture(std::unique_ptr<VulkanTexture> texture)
{
    VulkanTexture& result = *texture;
    d_textures.emplace(result.getName(), std::move(texture));
    if (Logger* logger = Logger::getSingletonPtr())
        logger->logEvent("[VulkanRenderer] Created texture: " + result.getName());
    return result;
}

//----------------------------------------------------------------------------//
Texture& VulkanRenderer::createTexture(const String& name)
{
    throwIfNameExists(name);
    return addTexture(std::make_unique<VulkanTexture>(*d_device, name));
}

//----------------------------------------------------------------------------//
Texture& VulkanRenderer::createTexture(const String& name, const String& filename, const String& resourceGroup)
{
    throwIfNameExists(name);
    auto texture = std::make_unique<VulkanTexture>(*d_device, name);
    texture->loadFromFile(filename, resourceGroup);
    return addTexture(std::move(texture));
}

//----------------------------------------------------------------------------//
Texture& VulkanRenderer::createTexture(const String& name, const Sizef& size)
{
    throwIfNameExists(name);
    auto texture = std::make_unique<VulkanTexture>(*d_device, name);
    texture->setSize(size);
    return addTexture(std::move(texture));
}

//----------------------------------------------------------------------------//
Texture& VulkanRenderer::createTexture(const String& name, VkImageView view, const Sizef& size)
{
    throwIfNameExists(name);
    auto texture = std::make_unique<VulkanTexture>(*d_device, name);
    texture->setView(view, size);
    return addTexture(std::move(texture));
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroyTexture(Texture& texture)
{
    // A copy because the name of the texture is destroyed with it
    const String name = texture.getName();
    destroyTexture(name);
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroyTexture(const String& name)
{
    if (d_textures.erase(name) == 0)
        return;
    if (Logger* logger = Logger::getSingletonPtr())
        logger->logEvent("[VulkanRenderer] Destroyed texture: " + name);
}

//----------------------------------------------------------------------------//
void VulkanRenderer::destroyAllTextures()
{
    while (!d_textures.empty())
        destroyTexture(*d_textures.begin()->second);
}

//----------------------------------------------------------------------------//
Texture& VulkanRenderer::getTexture(const String& name) const
{
    const auto it = d_textures.find(name);
    if (it == d_textures.end())
        throw UnknownObjectException("Texture does not exist: " + name);
    return *it->second;
}

//----------------------------------------------------------------------------//
bool VulkanRenderer::isTextureDefined(const String& name) const
{
    return d_textures.find(name) != d_textures.end();
}

//----------------------------------------------------------------------------//
void VulkanRenderer::setDisplaySize(const Sizef& size)
{
    if (size == d_displaySize)
        return;

    d_displaySize = size;
    Rectf area = d_defaultTarget->getArea();
    area.setSize(size);
    d_defaultTarget->setArea(area);
}

//----------------------------------------------------------------------------//
unsigned int VulkanRenderer::getMaxTextureSize() const
{
    return d_device->getMaxImageSize();
}

}
