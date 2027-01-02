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
#include "RenderTarget.h"

#include <cmath>

namespace CEGUI
{

//----------------------------------------------------------------------------//
VulkanViewportTarget::VulkanViewportTarget(VulkanRenderer& owner, const Rectf& area) :
    d_owner(owner)
{
    setArea(area);
}

//----------------------------------------------------------------------------//
void VulkanViewportTarget::activate()
{
    if (!d_matrixValid)
        updateMatrix();

    VulkanDrawTarget target;
    target.d_viewport = d_area;
    d_owner.getDevice().setTarget(target);
    d_owner.setViewProjectionMatrix(d_matrix);
    RenderTarget::activate();
}

//----------------------------------------------------------------------------//
void VulkanViewportTarget::updateMatrix() const
{
    RenderTarget::updateMatrix(createViewProjMatrixForDirect3D());
}

//----------------------------------------------------------------------------//
VulkanTextureTarget::VulkanTextureTarget(VulkanRenderer& owner, VulkanTexture& texture, bool addStencilBuffer) :
    TextureTarget(addStencilBuffer),
    d_owner(owner),
    d_texture(texture)
{
}

//----------------------------------------------------------------------------//
VulkanTextureTarget::~VulkanTextureTarget()
{
    d_owner.destroyTexture(d_texture);
}

//----------------------------------------------------------------------------//
void VulkanTextureTarget::activate()
{
    if (!d_matrixValid)
        updateMatrix();

    VulkanDrawTarget target;
    target.d_framebuffer = d_texture.getFramebuffer();
    target.d_framebufferSize = d_texture.getExtent();
    // An area without a texture is never drawn
    if (target.d_framebuffer)
        target.d_viewport = d_area;
    d_owner.getDevice().setTarget(target);
    d_owner.setViewProjectionMatrix(d_matrix);
    RenderTarget::activate();
}

//----------------------------------------------------------------------------//
void VulkanTextureTarget::updateMatrix() const
{
    RenderTarget::updateMatrix(createViewProjMatrixForDirect3D());
}

//----------------------------------------------------------------------------//
void VulkanTextureTarget::clear()
{
    if (d_texture.getFramebuffer())
        d_owner.getDevice().clearTarget(d_texture.getFramebuffer(), d_texture.getExtent());
}

//----------------------------------------------------------------------------//
void VulkanTextureTarget::declareRenderSize(const Sizef& size)
{
    if (d_area.getWidth() >= size.d_width && d_area.getHeight() >= size.d_height)
        return;

    const Sizef newSize(std::ceil(size.d_width), std::ceil(size.d_height));
    d_texture.setSize(newSize, true);
    setArea(Rectf(d_area.getPosition(), newSize));
}

}
