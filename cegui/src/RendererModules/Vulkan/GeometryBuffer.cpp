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
#include "ShaderWrapper.h"
#include "Texture.h"

#include "CEGUI/Exceptions.h"
#include "CEGUI/RenderEffect.h"
#include "CEGUI/RenderMaterial.h"
#include "CEGUI/RenderTarget.h"
#include "CEGUI/ShaderParameterBindings.h"

namespace CEGUI
{

namespace
{
//----------------------------------------------------------------------------//
VkDescriptorSet getDescriptorSet(const Texture* texture)
{
    return texture ? static_cast<const VulkanTexture*>(texture)->getDescriptorSet() : VK_NULL_HANDLE;
}

}

//----------------------------------------------------------------------------//
VulkanGeometryBuffer::VulkanGeometryBuffer(VulkanRenderer& owner, RefCounted<RenderMaterial> renderMaterial) :
    GeometryBuffer(renderMaterial),
    d_owner(owner)
{
}

//----------------------------------------------------------------------------//
Rectf VulkanGeometryBuffer::getClipArea(const Rectf& viewport) const
{
    if (!d_clippingActive)
        return viewport;

    Rectf area = d_preparedClippingRegion;
    area.offset(viewport.getPosition());
    return area;
}

//----------------------------------------------------------------------------//
void VulkanGeometryBuffer::updateMatrix() const
{
    if (d_matrixValid && isRenderTargetDataValid(d_owner.getActiveRenderTarget()))
        return;

    d_matrix = d_owner.getViewProjectionMatrix() * getModelMatrix();
    d_matrixValid = true;
}

//----------------------------------------------------------------------------//
void VulkanGeometryBuffer::draw(std::uint32_t) const
{
    if (d_vertexData.empty() || (d_clippingActive && d_preparedClippingRegion.empty()))
        return;

    const auto* shader = dynamic_cast<const VulkanShaderWrapper*>(d_renderMaterial->getShaderWrapper());
    if (!shader)
        throw RendererException("The Vulkan renderer does not support custom shaders.");

    updateMatrix();
    ShaderParameterBindings& parameters = *d_renderMaterial->getShaderParamBindings();
    parameters.setModelViewProjMatrix(d_matrix);
    parameters.setAlphaFactor(d_alpha);

    VulkanDevice& device = d_owner.getDevice();
    const DefaultShaderType shaderType = shader->getType();
    const int passCount = d_effect ? d_effect->getPassCount() : 1;
    for (int pass = 0; pass < passCount; ++pass)
    {
        if (d_effect)
            d_effect->performPreRenderFunctions(pass);

        d_renderMaterial->prepareForRendering();

        VulkanDrawCall drawCall{};
        drawCall.d_shader = shaderType;
        drawCall.d_blendMode = d_blendMode;
        drawCall.d_clipArea = getClipArea(device.getTarget().d_viewport);
        drawCall.d_matrix = &parameters.getModelViewProjMatrix();
        drawCall.d_alpha = parameters.getAlphaFactor();
        drawCall.d_vertexData = &d_vertexData;
        drawCall.d_vertexCount = static_cast<std::uint32_t>(d_vertexCount);

        bool hasTextures = true;
        if (shaderType != DefaultShaderType::Solid)
        {
            drawCall.d_textures[0] = getDescriptorSet(parameters.getMainTexture());
            hasTextures = drawCall.d_textures[0] != VK_NULL_HANDLE;
        }
        if (shaderType == DefaultShaderType::CurveText)
        {
            drawCall.d_textures[1] = getDescriptorSet(parameters.getBandTexture());
            hasTextures = hasTextures && drawCall.d_textures[1] != VK_NULL_HANDLE;
        }
        if (hasTextures)
            device.draw(drawCall);
    }

    if (d_effect)
        d_effect->performPostRenderFunctions();

    updateRenderTargetData(d_owner.getActiveRenderTarget());
}

}
