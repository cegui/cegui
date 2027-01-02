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
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/RenderMaterial.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"

#include <boost/test/unit_test.hpp>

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

BOOST_AUTO_TEST_SUITE_END()
