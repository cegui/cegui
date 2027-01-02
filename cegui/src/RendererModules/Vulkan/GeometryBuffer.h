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
#ifndef _CEGUIVulkanGeometryBuffer_h_
#define _CEGUIVulkanGeometryBuffer_h_

#include "CEGUI/GeometryBuffer.h"

namespace CEGUI
{
class VulkanRenderer;

class VulkanGeometryBuffer : public GeometryBuffer
{
public:
    VulkanGeometryBuffer(VulkanRenderer& owner, RefCounted<RenderMaterial> renderMaterial);

    void draw(std::uint32_t drawModeMask = DrawModeMaskAll) const override;

private:
    //! Returns the part of the render target in which the geometry is visible.
    Rectf getClipArea(const Rectf& viewport) const;
    void updateMatrix() const;

    VulkanRenderer& d_owner;
    //! Product of the matrix of the last render target and the model matrix
    mutable glm::mat4 d_matrix{ 1.f };
};

}

#endif
