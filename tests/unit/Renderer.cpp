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
#include "CEGUI/Exceptions.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/RenderMaterial.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/RenderTarget.h"
#include "CEGUI/ShaderParameterBindings.h"
#include "CEGUI/System.h"

#include <boost/test/unit_test.hpp>

#include <string>
#include <vector>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(RendererTests)

BOOST_AUTO_TEST_CASE(DefaultShadersBelongToTheirGeometryBuffers)
{
    Renderer& renderer = *System::getSingleton().getRenderer();
    const ShaderWrapper* solid = renderer.getDefaultShaderWrapper(DefaultShaderType::Solid);
    const ShaderWrapper* textured = renderer.getDefaultShaderWrapper(DefaultShaderType::Textured);
    BOOST_CHECK(solid && textured && solid != textured);

    GeometryBuffer& solidBuffer = renderer.createGeometryBufferColoured();
    GeometryBuffer& texturedBuffer = renderer.createGeometryBufferTextured();
    BOOST_CHECK_EQUAL(solidBuffer.getRenderMaterial()->getShaderWrapper(), solid);
    BOOST_CHECK_EQUAL(texturedBuffer.getRenderMaterial()->getShaderWrapper(), textured);

    renderer.destroyGeometryBuffer(solidBuffer);
    BOOST_CHECK_NE(&renderer.createGeometryBufferTextured(), &solidBuffer);
    GeometryBuffer& reused = renderer.createGeometryBufferColoured();
    BOOST_CHECK_EQUAL(&reused, &solidBuffer);
}

BOOST_AUTO_TEST_CASE(VertexAttributesFormTheLayout)
{
    Renderer& renderer = *System::getSingleton().getRenderer();
    BOOST_CHECK(renderer.createGeometryBufferColoured().getVertexLayout() == VertexLayout::Coloured);

    GeometryBuffer& buffer = renderer.createGeometryBufferTextured();
    BOOST_CHECK(buffer.getVertexLayout() == VertexLayout::Textured);
    BOOST_CHECK_EQUAL(buffer.getVertexAttributeElementCount(), 9);

    buffer.addVertexAttribute(VertexAttributeType::TexCoord0);
    BOOST_CHECK(buffer.getVertexLayout() == VertexLayout::Custom);
    BOOST_CHECK_EQUAL(buffer.getVertexAttributeElementCount(), 11);

    buffer.resetVertexAttributes();
    BOOST_CHECK_EQUAL(buffer.getVertexAttributeElementCount(), 0);
    buffer.addVertexAttribute(VertexAttributeType::Position0);
    buffer.addVertexAttribute(VertexAttributeType::Colour0);
    buffer.addVertexAttribute(VertexAttributeType::TexCoord0);
    BOOST_CHECK(buffer.getVertexLayout() == VertexLayout::Textured);
}

BOOST_AUTO_TEST_CASE(DirectShaderParametersCanBeUsedByName)
{
    ShaderParameterBindings bindings;
    BOOST_CHECK(!bindings.hasAlphaFactor());
    BOOST_CHECK(!bindings.getParameter("alphaFactor"));

    bindings.setParameter("alphaFactor", 0.5f);
    BOOST_CHECK_EQUAL(bindings.getAlphaFactor(), 0.5f);
    bindings.setAlphaFactor(0.25f);
    BOOST_REQUIRE(bindings.getParameter("alphaFactor"));
    BOOST_CHECK_EQUAL(static_cast<ShaderParameterFloat*>(bindings.getParameter("alphaFactor"))->d_parameterValue, 0.25f);
    BOOST_CHECK_THROW(bindings.setParameter("alphaFactor", 1), InvalidRequestException);

    bindings.setModelViewProjMatrix(glm::mat4(2.f));
    bindings.setMainTexture(nullptr);
    bindings.setParameter("own", 3);
    bindings.setParameter("own", 1.5f); // replaces the integer
    std::vector<std::string> names;
    bindings.forEachParameter([&](const std::string& name, const ShaderParameter&) { names.push_back(name); });
    const std::vector<std::string> expected{ "texture0", "modelViewProjMatrix", "alphaFactor", "own" };
    BOOST_CHECK_EQUAL_COLLECTIONS(names.begin(), names.end(), expected.begin(), expected.end());
    BOOST_CHECK(bindings.getParameter("own")->getType() == ShaderParamType::Float);

    bindings.removeParameter("alphaFactor");
    bindings.removeParameter("own");
    BOOST_CHECK(!bindings.hasAlphaFactor());
    BOOST_CHECK(bindings.getShaderParameterBindings().empty());
}

BOOST_AUTO_TEST_CASE(CurveTextNeedsSupport)
{
    Renderer& renderer = *System::getSingleton().getRenderer();
    Texture& texture = renderer.createTexture("RendererTests");
    BOOST_CHECK(!renderer.isCurveTextSupported());
    BOOST_CHECK_THROW(renderer.createGeometryBufferCurveText(texture, texture), InvalidRequestException);
    renderer.destroyTexture(texture);

    ShaderParameterBindings bindings;
    bindings.setParameter(ShaderParameterBindings::BandTextureName, &texture);
    BOOST_CHECK_EQUAL(bindings.getBandTexture(), &texture);
    bindings.removeParameter(ShaderParameterBindings::BandTextureName);
    BOOST_CHECK(!bindings.hasBandTexture());
}

BOOST_AUTO_TEST_CASE(ViewProjectionMatricesDifferOnlyInDepth)
{
    RenderTarget& target = *System::getSingleton().getRenderer()->createViewportTarget(Rectf(0.f, 0.f, 800.f, 600.f));
    for (const float fovY : { glm::radians(30.f), glm::radians(75.f) })
    {
        target.setFovY(fovY);
        const glm::mat4 openGL = target.createViewProjMatrixForOpenGL();
        const glm::mat4 direct3D = target.createViewProjMatrixForDirect3D();
        for (const glm::vec3& position : { glm::vec3(0.f, 0.f, 0.f), glm::vec3(800.f, 600.f, 0.f), glm::vec3(200.f, 500.f, 90.f) })
        {
            const glm::vec4 a = openGL * glm::vec4(position, 1.f);
            const glm::vec4 b = direct3D * glm::vec4(position, 1.f);
            BOOST_CHECK_SMALL(a.x / a.w - b.x / b.w, 1e-4f);
            BOOST_CHECK_SMALL(a.y / a.w - b.y / b.w, 1e-4f);
            BOOST_CHECK_SMALL((a.z / a.w + 1.f) / 2.f - b.z / b.w, 1e-4f);
        }

        // The area fills the screen if nothing is rotated
        const glm::vec4 corner = direct3D * glm::vec4(0.f, 0.f, 0.f, 1.f);
        BOOST_CHECK_SMALL(corner.x / corner.w + 1.f, 1e-4f);
        BOOST_CHECK_SMALL(corner.y / corner.w - 1.f, 1e-4f);
    }
    System::getSingleton().getRenderer()->destroyViewportTarget(&target);
}

BOOST_AUTO_TEST_SUITE_END()
