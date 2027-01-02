/***********************************************************************
    created:    Sat Feb 18 2012
    author:     Paul D Turner <paul@cegui.org.uk>
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2012 Paul D Turner & The CEGUI Development Team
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
#include "CEGUI/RenderTarget.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/RenderQueue.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/glm.hpp>
#if (GLM_VERSION_MAJOR == 0 && GLM_VERSION_MINOR <= 9 && GLM_VERSION_PATCH <= 3)
    #include <glm/gtx/constants.hpp>
#else
    #include <glm/gtc/constants.hpp>
#endif
#include <glm/gtc/type_ptr.hpp>

namespace CEGUI
{
//----------------------------------------------------------------------------//

const String RenderTarget::EventNamespace("RenderTarget");
const String RenderTarget::EventAreaChanged("AreaChanged");

//----------------------------------------------------------------------------//
RenderTarget::RenderTarget():
    d_activationCounter(0),
    d_area(0, 0, 0, 0),
    d_matrixValid(false),
    d_matrix(1.0f),
    d_viewDistance(0),
    d_fovY(glm::radians(30.0f))
{
    // Call the setter function to ensure that the half-angle tangens value is set correctly
    setFovY(d_fovY);
}

//----------------------------------------------------------------------------//
RenderTarget::~RenderTarget()
{}

//----------------------------------------------------------------------------//
void RenderTarget::activate()
{
    Renderer& owner = getOwner();

    owner.setActiveRenderTarget(this);

    ++d_activationCounter;

    if(d_activationCounter == 0)
        owner.invalidateGeomBufferMatrices(this);
}

//----------------------------------------------------------------------------//
void RenderTarget::deactivate()
{
}

//----------------------------------------------------------------------------//
void RenderTarget::unprojectPoint(const GeometryBuffer& buff, const glm::vec2& p_in, glm::vec2& p_out) const
{
    if (!d_matrixValid)
        updateMatrix();

    const glm::mat4 modelMatrix = buff.getModelMatrix();
    const glm::ivec4 viewPort = glm::ivec4(
        static_cast<int>(d_area.left()),
        static_cast<int>(d_area.top()),
        static_cast<int>(d_area.getWidth()),
        static_cast<int>(d_area.getHeight()));

    // Two points of the ray through the given point, in the space of the geometry buffer
    const glm::vec3 screenPoint(p_in.x, d_area.getHeight() - p_in.y, 0.f);
    const glm::vec3 start = glm::unProject(screenPoint, modelMatrix, d_matrix, viewPort);
    const glm::vec3 end = glm::unProject(screenPoint + glm::vec3(0.f, 0.f, 1.f), modelMatrix, d_matrix, viewPort);

    // The geometry is in the plane z = 0
    const glm::vec3 ray = end - start;
    const float t = (ray.z != 0.f) ? -start.z / ray.z : 0.f;

    p_out.x = start.x + ray.x * t;
    p_out.y = start.y + ray.y * t;
}

//----------------------------------------------------------------------------//
void RenderTarget::draw(const GeometryBuffer& buffer,
    std::uint32_t drawModeMask)
{
    buffer.draw(drawModeMask);
}

//----------------------------------------------------------------------------//
void RenderTarget::draw(const RenderQueue& queue,
    std::uint32_t drawModeMask)
{
    queue.draw(drawModeMask);
}

//----------------------------------------------------------------------------//
unsigned int RenderTarget::getActivationCounter() const
{
    return d_activationCounter;
}

//----------------------------------------------------------------------------//
void RenderTarget::setArea(const Rectf& area)
{
    d_area = area;
    d_matrixValid = false;

    RenderTargetEventArgs args(this);
    fireEvent(RenderTarget::EventAreaChanged, args);
}

//----------------------------------------------------------------------------//
const Rectf& RenderTarget::getArea() const
{
    return d_area;
}

//----------------------------------------------------------------------------//
glm::mat4 RenderTarget::createViewProjMatrix(bool isDepthFromZeroToOne) const
{
    const float w = d_area.getWidth();
    const float h = d_area.getHeight();

    // Use a size of 1 for an empty area because the calculations divide by it
    const bool widthAndHeightNotZero = ( w != 0.0f ) && ( h != 0.0f);

    const float aspect = widthAndHeightNotZero ? w / h : 1.0f;
    const float midx = widthAndHeightNotZero ? w * 0.5f : 0.5f;
    const float midy = widthAndHeightNotZero ? h * 0.5f : 0.5f;
    d_viewDistance = midx / (aspect * d_fovY_halftan);

    const glm::vec3 eye(midx, midy, -d_viewDistance);
    const glm::vec3 center(midx, midy, 1);
    const glm::vec3 up(0, -1, 0);

    const float zNear = d_viewDistance * 0.5f;
    const float zFar = d_viewDistance * 2.0f;
    const float focalLength = 1.0f / d_fovY_halftan;

    glm::mat4 projectionMatrix(0.0f);
    projectionMatrix[0][0] = focalLength / aspect;
    projectionMatrix[1][1] = focalLength;
    projectionMatrix[2][2] = (isDepthFromZeroToOne ? zFar : zFar + zNear) / (zNear - zFar);
    projectionMatrix[2][3] = -1.0f;
    projectionMatrix[3][2] = (isDepthFromZeroToOne ? 1.0f : 2.0f) * zFar * zNear / (zNear - zFar);

    return projectionMatrix * glm::lookAt(eye, center, up);
}

//----------------------------------------------------------------------------//
glm::mat4 RenderTarget::createViewProjMatrixForOpenGL() const
{
    return createViewProjMatrix(false);
}

//----------------------------------------------------------------------------//
glm::mat4 RenderTarget::createViewProjMatrixForDirect3D() const
{
    return createViewProjMatrix(true);
}

//----------------------------------------------------------------------------//
void RenderTarget::updateMatrix(const glm::mat4& matrix) const
{
    d_matrix = matrix;

    d_matrixValid = true;
    //! This will trigger the RenderTarget to notify all of its GeometryBuffers to regenerate their matrices
    d_activationCounter = -1;
}

//----------------------------------------------------------------------------//
float RenderTarget::getFovY() const
{
    return d_fovY;
}

//----------------------------------------------------------------------------//
void RenderTarget::setFovY(const float fovY)
{
    d_fovY = fovY;

    d_fovY_halftan = std::tan(fovY * 0.5f);
}

}
