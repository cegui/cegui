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
#include "CEGUI/BitmapImage.h"
#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"
#include "CEGUI/Texture.h"

#include <boost/test/unit_test.hpp>

using namespace CEGUI;

BOOST_AUTO_TEST_SUITE(BitmapImageTests)

BOOST_AUTO_TEST_CASE(OnlyMatchingImagesAreCombined)
{
    Renderer& renderer = *System::getSingleton().getRenderer();
    Texture& firstTexture = renderer.createTexture("BitmapImageTests/First", Sizef(8.f, 8.f));
    Texture& secondTexture = renderer.createTexture("BitmapImageTests/Second", Sizef(8.f, 8.f));
    const Rectf area(0.f, 0.f, 8.f, 8.f);
    const Rectf clipper(0.f, 0.f, 4.f, 4.f);
    const Sizef resolution(640.f, 480.f);
    const BitmapImage first("first", &firstTexture, area, glm::vec2(0.f), AutoScaledMode::Disabled, resolution);
    const BitmapImage second("second", &secondTexture, area, glm::vec2(0.f), AutoScaledMode::Disabled, resolution);

    std::vector<GeometryBuffer*> buffers;
    const auto draw = [&](const BitmapImage& image, const Rectf* clipArea, float alpha)
    {
        image.createRenderGeometry(buffers, ImageRenderSettings(area, clipArea, ColourRect(0xFFFFFFFF), alpha), 0);
        return buffers.size();
    };

    BOOST_TEST(draw(first, nullptr, 1.f) == 1u);
    BOOST_TEST(draw(first, nullptr, 1.f) == 1u);
    BOOST_TEST(draw(first, &clipper, 1.f) == 2u);
    BOOST_TEST(draw(first, &clipper, 1.f) == 2u);
    BOOST_TEST(draw(first, &clipper, 0.5f) == 3u);

    // The last image should be drawn above the second one
    BOOST_TEST(draw(second, &clipper, 0.5f) == 4u);
    BOOST_TEST(draw(first, &clipper, 0.5f) == 5u);

    for (GeometryBuffer* const buffer : buffers)
        renderer.destroyGeometryBuffer(*buffer);
    renderer.destroyTexture(firstTexture);
    renderer.destroyTexture(secondTexture);
}

BOOST_AUTO_TEST_SUITE_END()
