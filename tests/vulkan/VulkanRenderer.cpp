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
#include <boost/test/unit_test.hpp>

#include "HeadlessContext.h"

#include "CEGUI/CEGUI.h"

using namespace CEGUI;

namespace
{
struct VulkanFixture
{
    VulkanFixture() : d_renderer(static_cast<VulkanRenderer&>(d_context.createRenderer())) {}

    ~VulkanFixture()
    {
        d_context.destroyRenderer();
        BOOST_CHECK_EQUAL(d_context.takeErrorCount(), 0);
    }

    HeadlessContext& d_context = static_cast<HeadlessContext&>(RendererTestContext::instance());
    VulkanRenderer& d_renderer;
};

boost::test_tools::assertion_result hasContext(boost::unit_test::test_unit_id)
{
    return RendererTestContext::instance().isValid();
}

}

BOOST_AUTO_TEST_SUITE(Vulkan, *boost::unit_test::precondition(hasContext))

BOOST_FIXTURE_TEST_CASE(ShowsAnImageOfTheApplication, VulkanFixture)
{
    const Texture& texture = d_renderer.createTexture("scene", d_context.createSceneImage({ { 1.f, 0.f, 1.f, 1.f } }), Sizef(16.f, 16.f));
    GeometryBuffer& buffer = d_renderer.createGeometryBufferTextured();
    buffer.setMainTexture(&texture);
    const auto vertex = [](float x, float y) { return TexturedColouredVertex(glm::vec3(x, y, 0.f), glm::vec4(1.f), glm::vec2(x / 16.f, y / 16.f)); };
    const TexturedColouredVertex vertices[] = { vertex(0.f, 0.f), vertex(0.f, 16.f), vertex(16.f, 16.f) };
    buffer.appendGeometry(vertices, 3);

    d_context.beginPicture();
    d_renderer.beginRendering();
    RenderingSurface surface(d_renderer.getDefaultRenderTarget());
    surface.addGeometryBuffer(RenderQueueID::Base, buffer);
    surface.draw();
    d_renderer.endRendering();
    const std::vector<unsigned char> pixels = d_context.finishPicture();
    const unsigned char* const pixel = &pixels[(10 * RendererTestContext::Width + 4) * 4];
    BOOST_CHECK_EQUAL(static_cast<int>(pixel[0]), 255);
    BOOST_CHECK_EQUAL(static_cast<int>(pixel[1]), 0);
    BOOST_CHECK_EQUAL(static_cast<int>(pixel[2]), 255);
}

BOOST_FIXTURE_TEST_CASE(ReportsAMissingFrame, VulkanFixture)
{
    BOOST_CHECK_THROW(d_renderer.beginRendering(), InvalidRequestException);
    BOOST_CHECK_THROW(d_renderer.beginFrame(VK_NULL_HANDLE, 0), InvalidRequestException);
}

BOOST_AUTO_TEST_SUITE_END()
