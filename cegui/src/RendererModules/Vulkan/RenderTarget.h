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
#ifndef _CEGUIVulkanRenderTarget_h_
#define _CEGUIVulkanRenderTarget_h_

#include "Texture.h"

#include "CEGUI/TextureTarget.h"

namespace CEGUI
{

//! Target in the render pass of the application
class VulkanViewportTarget : virtual public RenderTarget
{
public:
    VulkanViewportTarget(VulkanRenderer& owner, const Rectf& area);

    void activate() override;
    void updateMatrix() const override;
    bool isImageryCache() const override { return false; }
    VulkanRenderer& getOwner() override { return d_owner; }

private:
    VulkanRenderer& d_owner;
};

//! Target that draws into a texture
class VulkanTextureTarget : public TextureTarget
{
public:
    VulkanTextureTarget(VulkanRenderer& owner, VulkanTexture& texture, bool addStencilBuffer);
    ~VulkanTextureTarget() override;

    void activate() override;
    void updateMatrix() const override;
    bool isImageryCache() const override { return true; }
    VulkanRenderer& getOwner() override { return d_owner; }
    void clear() override;
    Texture& getTexture() const override { return d_texture; }
    void declareRenderSize(const Sizef& size) override;

private:
    VulkanRenderer& d_owner;
    //! Owned by the renderer, but destroyed by this target
    VulkanTexture& d_texture;
};

}

#endif
