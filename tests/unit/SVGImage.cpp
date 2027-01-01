/***************************************************************************
 *   Copyright (C) 2026 Florian Richter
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
#include "CEGUI/Image.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/XMLParser.h"
#include "CEGUI/svg/SVGData.h"
#include "CEGUI/svg/SVGImage.h"

#include <boost/test/data/monomorphic.hpp>
#include <boost/test/data/test_case.hpp>
#include <boost/test/unit_test.hpp>

#include <cmath>

using namespace CEGUI;
namespace bdata = boost::unit_test::data;
namespace tt = boost::test_tools;

namespace
{
//! Bounds, area and first colour of the drawn triangles
struct DrawnShape
{
    Rectf bounds;
    float area = 0.f;
    glm::vec4 colour;
    size_t vertexCount = 0;
};

DrawnShape draw(const SVGData& svg, float scale, bool antiAliased)
{
    SVGImage image("SVGTest", const_cast<SVGData&>(svg));
    image.setUseGeometryAntialiasing(antiAliased);
    std::vector<GeometryBuffer*> buffers;
    image.createRenderGeometry(buffers, ImageRenderSettings(Rectf(glm::vec2(0.f, 0.f), Sizef(svg.getWidth() * scale, svg.getHeight() * scale))), 0);

    DrawnShape result;
    for (GeometryBuffer* const buffer : buffers)
    {
        const std::vector<float>& data = buffer->getVertexData();
        const size_t stride = buffer->getVertexAttributeElementCount();
        std::vector<glm::vec2> points;
        for (size_t i = 0; i + stride <= data.size(); i += stride)
        {
            const glm::vec4 pos = buffer->getModelMatrix() * glm::vec4(data[i], data[i + 1], data[i + 2], 1.f);
            BOOST_TEST_REQUIRE(std::isfinite(pos.x));
            BOOST_TEST_REQUIRE(std::isfinite(pos.y));
            const glm::vec2 point(pos.x, pos.y);
            if (!result.vertexCount++)
            {
                result.bounds = Rectf(point, point);
                result.colour = glm::vec4(data[i + 3], data[i + 4], data[i + 5], data[i + 6]);
            }
            result.bounds.d_min = glm::min(result.bounds.d_min, point);
            result.bounds.d_max = glm::max(result.bounds.d_max, point);
            points.push_back(point);
        }
        for (size_t i = 0; i + 2 < points.size(); i += 3)
        {
            const glm::vec2 a = points[i + 1] - points[i];
            const glm::vec2 b = points[i + 2] - points[i];
            result.area += std::abs(a.x * b.y - a.y * b.x) * 0.5f;
        }
        System::getSingleton().getRenderer()->destroyGeometryBuffer(*buffer);
    }
    return result;
}

DrawnShape drawXML(const String& shape, float scale = 1.f, bool antiAliased = false)
{
    SVGData svg("SVGTest");
    System::getSingleton().getXMLParser()->parseXMLString(svg,
        "<svg version=\"1.1\" width=\"100px\" height=\"100px\">" + shape + "</svg>", "");
    BOOST_TEST_REQUIRE(svg.getShapes().size() == 1u);
    return draw(svg, scale, antiAliased);
}

void checkBounds(const DrawnShape& shape, float left, float top, float right, float bottom, float tolerance = 0.01f)
{
    BOOST_TEST(std::abs(shape.bounds.left() - left) <= tolerance);
    BOOST_TEST(std::abs(shape.bounds.top() - top) <= tolerance);
    BOOST_TEST(std::abs(shape.bounds.right() - right) <= tolerance);
    BOOST_TEST(std::abs(shape.bounds.bottom() - bottom) <= tolerance);
}
}

BOOST_AUTO_TEST_SUITE(SVGImageTests)

BOOST_AUTO_TEST_CASE(FilledRectangle)
{
    const DrawnShape shape = drawXML("<rect x=\"10\" y=\"20\" width=\"30\" height=\"40\" fill=\"#ff0000\" fill-opacity=\"0.5\"/>", 2.f);
    checkBounds(shape, 20.f, 40.f, 80.f, 120.f);
    BOOST_TEST(shape.area == 60.f * 80.f, tt::tolerance(0.001f));
    BOOST_TEST((shape.colour == glm::vec4(1.f, 0.f, 0.f, 0.5f)));
}

BOOST_AUTO_TEST_CASE(TransformedRectangle)
{
    // Twice as wide and moved by (5, 6)
    checkBounds(drawXML("<rect width=\"10\" height=\"20\" transform=\"matrix(2 0 0 1 5 6)\"/>"), 5.f, 6.f, 25.f, 26.f);
}

BOOST_AUTO_TEST_CASE(CircleAndEllipse)
{
    const float pi = 3.14159265f;
    const DrawnShape circle = drawXML("<circle cx=\"50\" cy=\"40\" r=\"20\"/>", 4.f);
    checkBounds(circle, 120.f, 80.f, 280.f, 240.f, 1.f);
    BOOST_TEST(circle.area == pi * 80.f * 80.f, tt::tolerance(0.02f));

    const DrawnShape ellipse = drawXML("<ellipse cx=\"50\" cy=\"40\" rx=\"20\" ry=\"10\"/>", 4.f);
    checkBounds(ellipse, 120.f, 120.f, 280.f, 200.f, 1.f);
    BOOST_TEST(ellipse.area == pi * 80.f * 40.f, tt::tolerance(0.02f));

    const DrawnShape ring = drawXML("<circle cx=\"50\" cy=\"50\" r=\"20\" fill=\"none\" stroke=\"black\" stroke-width=\"4\"/>", 4.f);
    checkBounds(ring, 112.f, 112.f, 288.f, 288.f, 1.f);
    BOOST_TEST(ring.area == 2.f * pi * 80.f * 16.f, tt::tolerance(0.02f));
}

BOOST_AUTO_TEST_CASE(LineCaps)
{
    const String line = "<line x1=\"20\" y1=\"50\" x2=\"80\" y2=\"50\" stroke=\"black\" stroke-width=\"10\" stroke-linecap=\"";
    checkBounds(drawXML(line + "butt\"/>"), 20.f, 45.f, 80.f, 55.f);
    checkBounds(drawXML(line + "square\"/>"), 15.f, 45.f, 85.f, 55.f);
    checkBounds(drawXML(line + "round\"/>"), 15.f, 45.f, 85.f, 55.f, 0.5f);
}

BOOST_AUTO_TEST_CASE(LineJoins)
{
    const String line = "<polyline points=\"20,20 80,20 80,80\" fill=\"none\" stroke=\"black\" stroke-width=\"10\" stroke-miterlimit=\"4\" stroke-linejoin=\"";
    const DrawnShape miter = drawXML(line + "miter\"/>");
    const DrawnShape round = drawXML(line + "round\"/>");
    const DrawnShape bevel = drawXML(line + "bevel\"/>");
    for (const DrawnShape& shape : {miter, round, bevel})
        checkBounds(shape, 20.f, 15.f, 85.f, 80.f, 0.5f);

    // The corner gets smaller
    BOOST_TEST(miter.area > round.area);
    BOOST_TEST(round.area > bevel.area);
}

const char* const Shapes[] = {
    "<rect x=\"20\" y=\"20\" width=\"50\" height=\"40\" stroke=\"black\" stroke-width=\"5\"/>",
    "<circle cx=\"50\" cy=\"50\" r=\"20\"/>",
    "<circle cx=\"50\" cy=\"50\" r=\"20\" stroke=\"black\" stroke-width=\"5\"/>",
    "<ellipse cx=\"50\" cy=\"50\" rx=\"20\" ry=\"30\"/>",
    "<ellipse cx=\"50\" cy=\"50\" rx=\"20\" ry=\"30\" stroke=\"black\" stroke-width=\"5\"/>",
    "<line x1=\"20\" y1=\"20\" x2=\"80\" y2=\"60\" stroke=\"black\" stroke-width=\"5\" stroke-linecap=\"round\"/>",
    "<polyline points=\"20,20 80,20 50,80\" fill=\"none\" stroke=\"black\" stroke-width=\"5\" stroke-linejoin=\"round\" stroke-linecap=\"square\"/>",
    "<polyline points=\"20,20 80,20 50,80\" fill=\"none\" stroke=\"black\" stroke-width=\"5\" stroke-linejoin=\"bevel\"/>",
    "<polygon points=\"20,20 80,20 50,80\" stroke=\"black\" stroke-width=\"5\" stroke-linejoin=\"miter\"/>"};

BOOST_DATA_TEST_CASE(AntiAliasedShapesHaveTheSameSize, bdata::make(Shapes), shape)
{
    const DrawnShape plain = drawXML(shape, 2.f, false);
    const DrawnShape smooth = drawXML(shape, 2.f, true);
    BOOST_TEST(smooth.vertexCount > plain.vertexCount);
    checkBounds(smooth, plain.bounds.left(), plain.bounds.top(), plain.bounds.right(), plain.bounds.bottom(), 2.f);
}

BOOST_AUTO_TEST_CASE(Colours)
{
    const auto getColour = [](const String& colour) { return drawXML("<rect width=\"9\" height=\"9\" fill=\"" + colour + "\"/>").colour; };
    BOOST_TEST((getColour("#f00") == glm::vec4(1.f, 0.f, 0.f, 1.f)));
    BOOST_TEST((getColour("rgb(0, 255, 0)") == glm::vec4(0.f, 1.f, 0.f, 1.f)));
    for (const char* name : {"black", "green", "silver", "lime", "gray", "olive", "white", "yellow",
        "maroon", "navy", "red", "blue", "purple", "teal", "fuchsia", "aqua"})
        BOOST_CHECK_NO_THROW(getColour(name));
    BOOST_TEST((getColour("white") == glm::vec4(1.f, 1.f, 1.f, 1.f)));
    BOOST_CHECK_THROW(getColour("unknown"), SVGParsingException);
}

BOOST_AUTO_TEST_CASE(SampleFile)
{
    const SVGData svg("SVGTest", "SVGSampleImage.svg", "imagesets");
    BOOST_TEST(svg.getWidth() == 1024.f);
    BOOST_TEST(svg.getHeight() == 720.f);
    BOOST_TEST(svg.getShapes().size() == 15u);
    BOOST_TEST(draw(svg, 1.f, false).vertexCount > 0u);
    BOOST_TEST(draw(svg, 1.f, true).vertexCount > 0u);
}

BOOST_AUTO_TEST_SUITE_END()
