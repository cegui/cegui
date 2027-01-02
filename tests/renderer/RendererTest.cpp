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
#define BOOST_TEST_MODULE CEGUIRendererTests

#ifdef CEGUI_BOOST_TEST_HEADER_ONLY
#   include <boost/test/included/unit_test.hpp>
#else
#   include <boost/test/unit_test.hpp>
#endif

#include "RendererTestContext.h"

#include "CEGUI/CEGUI.h"

#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#ifndef CEGUI_SAMPLE_DATAPATH
#   define CEGUI_SAMPLE_DATAPATH "../../datafiles"
#endif

using namespace CEGUI;

namespace
{
constexpr int Width = 800;
constexpr int Height = 600;

using Pixel = std::array<int, 3>;

//! Pixels of a finished frame, the first row is at the top
class Picture
{
public:
    //! Finishes the current picture of the renderer.
    Picture() : d_pixels(RendererTestContext::instance().finishPicture()) {}

    Pixel at(int x, int y) const
    {
        const unsigned char* pixel = &d_pixels[(y * Width + x) * 4];
        return { pixel[0], pixel[1], pixel[2] };
    }

    //! Writes the picture into the folder CEGUI_TEST_PICTURES if it is set, for example to compare two versions of CEGUI.
    void save(const std::string& name) const
    {
        const char* const folder = std::getenv("CEGUI_TEST_PICTURES");
        if (!folder)
            return;

        std::ofstream file(std::string(folder) + "/" + name + ".ppm", std::ios::binary);
        file << "P6 " << Width << " " << Height << " 255\n";
        for (size_t i = 0; i < d_pixels.size(); i += 4)
            file.write(reinterpret_cast<const char*>(&d_pixels[i]), 3);
    }

private:
    std::vector<unsigned char> d_pixels;
};

//! Returns how much of the text in the first picture is at another place in the second one, 0 if they are equal.
double getDifference(const Picture& first, const Picture& second)
{
    double sum = 0.0;
    double difference = 0.0;
    for (int y = 0; y < Height; ++y)
    {
        for (int x = 0; x < Width; ++x)
        {
            sum += first.at(x, y)[0];
            difference += std::abs(first.at(x, y)[0] - second.at(x, y)[0]);
        }
    }
    BOOST_REQUIRE(sum > 0.0);
    return difference / sum;
}

//! Returns how many pixels of the text are neither black nor white, compared to the white ones.
double getBlurriness(const Picture& picture)
{
    int whiteCount = 0;
    int greyCount = 0;
    for (int y = 0; y < Height; ++y)
    {
        for (int x = 0; x < Width; ++x)
        {
            const int value = picture.at(x, y)[0];
            if (value == 255)
                ++whiteCount;
            else if (value != 0)
                ++greyCount;
        }
    }
    BOOST_REQUIRE(whiteCount > 0);
    return static_cast<double>(greyCount) / whiteCount;
}

//! Checks a colour with a tolerance for the rounding of different drivers.
void checkPixel(const Picture& picture, int x, int y, const Pixel& expected)
{
    const Pixel pixel = picture.at(x, y);
    for (size_t i = 0; i < 3; ++i)
        BOOST_CHECK_MESSAGE(std::abs(pixel[i] - expected[i]) <= 2, "pixel " << x << "," << y << " channel " << i <<
            " is " << pixel[i] << " instead of " << expected[i]);
}

//! Runs CEGUI with the renderer of the context and checks at the end that the graphics library reported no error.
struct RendererFixture
{
    RendererFixture() :
        d_renderer(RendererTestContext::instance().createRenderer()),
        d_context(System::getSingleton().createGUIContext(d_renderer.getDefaultRenderTarget()))
    {
        const char* const path = std::getenv("CEGUI_SAMPLE_DATAPATH");
        const std::string dataPath = path ? path : CEGUI_SAMPLE_DATAPATH;
        auto& provider = static_cast<DefaultResourceProvider&>(*System::getSingleton().getResourceProvider());
        for (const char* group : { "animations", "fonts", "imagesets", "layouts", "looknfeel", "schemes", "xml_schemas" })
            provider.setResourceGroupDirectory(group, dataPath + "/" + group + "/");

        AnimationManager::setDefaultResourceGroup("animations");
        Font::setDefaultResourceGroup("fonts");
        ImageManager::setImagesetDefaultResourceGroup("imagesets");
        Scheme::setDefaultResourceGroup("schemes");
        WidgetLookManager::setDefaultResourceGroup("looknfeel");
        WindowManager::setDefaultResourceGroup("layouts");
    }

    ~RendererFixture()
    {
        RendererTestContext::instance().destroyRenderer();
        BOOST_CHECK_EQUAL(RendererTestContext::instance().takeErrorCount(), 0);
    }

    //! Draws the geometry buffers in their order into an empty picture.
    Picture draw(const std::vector<GeometryBuffer*>& buffers)
    {
        RendererTestContext::instance().beginPicture();
        RenderingSurface surface(d_renderer.getDefaultRenderTarget());
        surface.addGeometryBuffers(RenderQueueID::Base, buffers);
        d_renderer.beginRendering();
        surface.draw();
        d_renderer.endRendering();
        return Picture();
    }

    //! Draws all windows into an empty picture.
    Picture drawWindows()
    {
        RendererTestContext::instance().beginPicture();
        System::getSingleton().injectTimePulse(0.1f);
        d_context.injectTimePulse(0.1f);
        System::getSingleton().renderAllGUIContexts();
        WindowManager::getSingleton().cleanDeadPool();
        return Picture();
    }

    GeometryBuffer& createRectangle(const Rectf& area, const glm::vec4& colour)
    {
        GeometryBuffer& buffer = d_renderer.createGeometryBufferColoured();
        std::vector<ColouredVertex> vertices;
        for (const glm::vec2& corner : getCorners(area))
            vertices.emplace_back(glm::vec3(corner, 0.f), colour);
        buffer.appendGeometry(vertices.data(), vertices.size());
        return buffer;
    }

    GeometryBuffer& createRectangle(const Rectf& area, const Texture& texture, const glm::vec4& colour = glm::vec4(1.f))
    {
        GeometryBuffer& buffer = d_renderer.createGeometryBufferTextured();
        buffer.setMainTexture(&texture);
        std::vector<TexturedColouredVertex> vertices;
        for (const glm::vec2& corner : getCorners(area))
            vertices.emplace_back(glm::vec3(corner, 0.f), colour,
                glm::vec2(corner.x == area.left() ? 0.f : 1.f, corner.y == area.top() ? 0.f : 1.f));
        buffer.appendGeometry(vertices.data(), vertices.size());
        return buffer;
    }

    //! Draws a text with its first baseline at y = 60.
    Picture drawText(Font& font, const String& text, float scale = 1.f)
    {
        RenderedText renderedText;
        renderedText.renderText(text, nullptr, &font);
        renderedText.updateDynamicObjectExtents(nullptr);
        renderedText.updateFormatting(static_cast<float>(Width));

        std::vector<GeometryBuffer*> buffers;
        renderedText.createRenderGeometry(buffers, glm::vec2(20.f, 20.f), nullptr, nullptr);
        for (GeometryBuffer* buffer : buffers)
            buffer->setScale(glm::vec2(scale, scale));
        return draw(buffers);
    }

    Font& createFont(const String& name, float size, bool curveGlyphs)
    {
        Font& font = FontManager::getSingleton().createFreeTypeFont(name, size, FontSizeUnit::Pixels, true, "DejaVuSans.ttf");
        font.setProperty("CurveGlyphs", curveGlyphs ? "true" : "false");
        return font;
    }

    //! Creates a texture with a red, a green, a blue and a white pixel.
    Texture& createTexture()
    {
        const unsigned char pixels[] = { 255, 0, 0, 255,  0, 255, 0, 255,  0, 0, 255, 255,  255, 255, 255, 255 };
        Texture& texture = d_renderer.createTexture("colours");
        texture.loadFromMemory(pixels, Sizef(2.f, 2.f), Texture::PixelFormat::Rgba);
        return texture;
    }

    Renderer& d_renderer;
    GUIContext& d_context;

private:
    static std::array<glm::vec2, 6> getCorners(const Rectf& area)
    {
        const glm::vec2 topLeft(area.left(), area.top()), bottomLeft(area.left(), area.bottom());
        const glm::vec2 topRight(area.right(), area.top()), bottomRight(area.right(), area.bottom());
        return { topLeft, bottomLeft, bottomRight, topRight, topLeft, bottomRight };
    }
};

//! Tells Boost.Test to skip the tests on computers without a usable graphics card.
boost::test_tools::assertion_result hasContext(boost::unit_test::test_unit_id)
{
    return RendererTestContext::instance().isValid();
}

}

BOOST_AUTO_TEST_SUITE(RendererModule, *boost::unit_test::precondition(hasContext))

BOOST_FIXTURE_TEST_CASE(DrawsColouredGeometryWithAlpha, RendererFixture)
{
    GeometryBuffer& opaque = createRectangle(Rectf(10, 10, 110, 60), glm::vec4(1.f, 0.f, 0.f, 1.f));
    GeometryBuffer& transparent = createRectangle(Rectf(60, 10, 160, 60), glm::vec4(0.f, 0.f, 1.f, 1.f));
    transparent.setAlpha(0.5f);

    const Picture picture = draw({ &opaque, &transparent });
    checkPixel(picture, 30, 30, { 255, 0, 0 });
    checkPixel(picture, 80, 30, { 128, 0, 128 });
    checkPixel(picture, 140, 30, { 0, 0, 128 });
    checkPixel(picture, 30, 70, { 0, 0, 0 });
}

BOOST_FIXTURE_TEST_CASE(DrawsTexturedGeometry, RendererFixture)
{
    const Texture& texture = createTexture();
    const Picture picture = draw({ &createRectangle(Rectf(10, 10, 110, 110), texture),
        &createRectangle(Rectf(200, 10, 300, 110), texture, glm::vec4(0.5f, 1.f, 1.f, 1.f)) });

    checkPixel(picture, 15, 15, { 255, 0, 0 });
    checkPixel(picture, 105, 15, { 0, 255, 0 });
    checkPixel(picture, 15, 105, { 0, 0, 255 });
    checkPixel(picture, 105, 105, { 255, 255, 255 });
    checkPixel(picture, 295, 105, { 128, 255, 255 });
}

BOOST_FIXTURE_TEST_CASE(ReadsTexturesBack, RendererFixture)
{
    std::vector<unsigned char> pixels(5 * 3 * 4);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = static_cast<unsigned char>(i * 4);

    Texture& texture = d_renderer.createTexture("texture");
    texture.loadFromMemory(pixels.data(), Sizef(5.f, 3.f), Texture::PixelFormat::Rgba);
    const unsigned char changed[] = { 1, 2, 3, 4,  5, 6, 7, 8 };
    texture.blitFromMemory(changed, Rectf(2.f, 1.f, 4.f, 2.f));
    std::copy(std::begin(changed), std::end(changed), pixels.begin() + (5 + 2) * 4);

    std::vector<unsigned char> result(pixels.size());
    texture.blitToMemory(result.data());
    BOOST_TEST(result == pixels, boost::test_tools::per_element());
}

BOOST_FIXTURE_TEST_CASE(KeepsTheOrderOfColouredAndTexturedGeometry, RendererFixture)
{
    const Texture& texture = createTexture();
    const Picture picture = draw({ &createRectangle(Rectf(0, 0, 90, 30), glm::vec4(1.f, 1.f, 0.f, 1.f)),
        &createRectangle(Rectf(30, 0, 60, 30), texture), &createRectangle(Rectf(50, 0, 60, 30), glm::vec4(0.f, 1.f, 1.f, 1.f)) });

    checkPixel(picture, 15, 15, { 255, 255, 0 });
    checkPixel(picture, 33, 3, { 255, 0, 0 });
    checkPixel(picture, 55, 15, { 0, 255, 255 });
    checkPixel(picture, 75, 15, { 255, 255, 0 });
}

BOOST_FIXTURE_TEST_CASE(ClipsAndMovesGeometry, RendererFixture)
{
    GeometryBuffer& buffer = createRectangle(Rectf(0, 0, 100, 100), glm::vec4(0.f, 1.f, 0.f, 1.f));
    buffer.setTranslation(glm::vec3(50.f, 20.f, 0.f));
    buffer.setClippingRegion(Rectf(0, 0, 90, 100)); // screen pixels, does not move with the geometry
    buffer.setClippingActive(true);

    const Picture picture = draw({ &buffer });
    checkPixel(picture, 49, 50, { 0, 0, 0 });
    checkPixel(picture, 51, 21, { 0, 255, 0 });
    checkPixel(picture, 89, 50, { 0, 255, 0 });
    checkPixel(picture, 91, 50, { 0, 0, 0 });
}

BOOST_FIXTURE_TEST_CASE(DrawsIntoATextureTarget, RendererFixture)
{
    TextureTarget& target = *d_renderer.createTextureTarget(false);
    target.declareRenderSize(Sizef(64.f, 32.f));
    target.clear();

    RendererTestContext::instance().beginPicture();
    d_renderer.beginRendering();
    {
        RenderingSurface surface(target);
        surface.addGeometryBuffer(RenderQueueID::Base, createRectangle(Rectf(0, 0, 32, 32), glm::vec4(1.f, 0.5f, 0.f, 1.f)));
        surface.draw();
    }
    d_renderer.endRendering();

    GeometryBuffer& buffer = d_renderer.createGeometryBufferTextured();
    const Texture& texture = target.getTexture();
    const float bottom = 32.f / texture.getSize().d_height;
    const float middle = 32.f / texture.getSize().d_width;
    const float y0 = target.getOwner().isTexCoordSystemFlipped() ? 1.f : 0.f;
    const float y1 = target.getOwner().isTexCoordSystemFlipped() ? 1.f - bottom : bottom;
    const auto vertex = [](float x, float y, float u, float v) { return TexturedColouredVertex(glm::vec3(x, y, 0.f), glm::vec4(1.f), glm::vec2(u, v)); };
    const TexturedColouredVertex vertices[] = {
        vertex(100, 100, 0, y0), vertex(100, 132, 0, y1), vertex(164, 132, 2 * middle, y1),
        vertex(164, 100, 2 * middle, y0), vertex(100, 100, 0, y0), vertex(164, 132, 2 * middle, y1) };
    buffer.setMainTexture(&texture);
    buffer.setBlendMode(BlendMode::RttPremultiplied);
    buffer.appendGeometry(vertices, 6);

    const Picture picture = draw({ &buffer });
    checkPixel(picture, 110, 116, { 255, 128, 0 });
    checkPixel(picture, 150, 116, { 0, 0, 0 });

    d_renderer.destroyTextureTarget(&target);
}

BOOST_FIXTURE_TEST_CASE(TextWithoutAntialiasingHasTheSameShape, RendererFixture)
{
    FontManager& fonts = FontManager::getSingleton();
    // Only one letter because hinting changes the distances between letters.
    const String text("S");
    const Picture smooth = drawText(fonts.createFreeTypeFont("smooth", 200.f, FontSizeUnit::Pixels, true, "DejaVuSans.ttf"), text);
    const Picture sharp = drawText(fonts.createFreeTypeFont("sharp", 200.f, FontSizeUnit::Pixels, false, "DejaVuSans.ttf"), text);
    smooth.save("text");
    sharp.save("text_without_antialiasing");
    BOOST_CHECK_LT(getDifference(smooth, sharp), 0.1);
}

BOOST_FIXTURE_TEST_CASE(CurveTextLooksLikeBitmapText, RendererFixture)
{
    BOOST_REQUIRE(d_renderer.isCurveTextSupported());
    const String text("The quick brown fox jumps over the lazy dog 0123456789 @&%$");
    for (const float size : { 12.f, 20.f, 60.f })
    {
        const String name = std::to_string(static_cast<int>(size));
        Font& curveFont = createFont("curves" + name, size, true);
        const Picture bitmaps = drawText(createFont("bitmaps" + name, size, false), text);
        const Picture curves = drawText(curveFont, text);
        bitmaps.save("text_bitmaps" + std::to_string(static_cast<int>(size)));
        curves.save("text_curves" + std::to_string(static_cast<int>(size)));
        BOOST_TEST_MESSAGE("size " << size << " difference " << getDifference(bitmaps, curves));
        BOOST_CHECK_LT(getDifference(bitmaps, curves), 0.1);
    }
}

BOOST_FIXTURE_TEST_CASE(ScaledCurveTextStaysSharp, RendererFixture)
{
    const Picture bitmaps = drawText(createFont("bitmaps", 20.f, false), "Sharp", 8.f);
    const Picture curves = drawText(createFont("curves", 20.f, true), "Sharp", 8.f);
    bitmaps.save("scaled_bitmaps");
    curves.save("scaled_curves");
    BOOST_TEST_MESSAGE("blurriness " << getBlurriness(bitmaps) << " " << getBlurriness(curves));
    BOOST_CHECK_LT(getBlurriness(curves), getBlurriness(bitmaps) / 4);
}

BOOST_FIXTURE_TEST_CASE(CurveTextKeepsEarlierGlyphs, RendererFixture)
{
    Font& bitmapFont = createFont("bitmaps", 30.f, false);
    Font& curveFont = createFont("curves", 30.f, true);

    // Outlines of many glyphs, so that the textures grow several times
    const auto drawGlyphs = [&](Font& font)
    {
        std::vector<GeometryBuffer*> buffers;
        ImageRenderSettings settings(Rectf(), nullptr, ColourRect(0xFFFFFFFF));
        int count = 0;
        for (const float thickness : { 1.f, 2.5f })
        {
            for (char32_t codePoint = U'!'; codePoint < U'\u0180'; ++codePoint)
            {
                if (!font.isCodepointAvailable(codePoint))
                    continue;
                const Image* const image = font.getOutline(font.getGlyphIndexForCodepoint(codePoint), thickness);
                if (!image)
                    continue;
                settings.d_destArea = Rectf(glm::vec2(5.f + 26.f * (count % 30), 25.f + 26.f * (count / 30)), image->getRenderedSize());
                image->createRenderGeometry(buffers, settings, 0);
                ++count;
            }
        }
        BOOST_CHECK_GT(count, 600);
        BOOST_CHECK_LT(buffers.size(), 10);
        return buffers;
    };

    const Picture bitmaps = draw(drawGlyphs(bitmapFont));
    const std::vector<GeometryBuffer*> curveBuffers = drawGlyphs(curveFont);
    const Picture curves = draw(curveBuffers);
    bitmaps.save("outlines_bitmaps");
    curves.save("outlines_curves");
    BOOST_TEST_MESSAGE("outlines difference " << getDifference(bitmaps, curves));
    BOOST_CHECK_LT(getDifference(bitmaps, curves), 0.1);

    RendererTestContext::instance().reloadTextures();
    BOOST_CHECK_EQUAL(getDifference(curves, draw(curveBuffers)), 0.0);
}

BOOST_FIXTURE_TEST_CASE(ClipsCurveText, RendererFixture)
{
    Font& font = createFont("curves", 100.f, true);
    const FontGlyph* const glyph = font.loadGlyph(font.getGlyphIndexForCodepoint(U'\u2588')); // a full block
    BOOST_REQUIRE((glyph && glyph->getImage()));
    const Rectf clipArea(30.f, 30.f, 50.f, 90.f);
    ImageRenderSettings settings(Rectf(glm::vec2(20.f, 100.f), glyph->getImage()->getRenderedSize()), &clipArea, ColourRect(0xFFFF8000), 0.5f);
    std::vector<GeometryBuffer*> buffers;
    glyph->getImage()->createRenderGeometry(buffers, settings, 0);

    const Picture picture = draw(buffers);
    checkPixel(picture, 31, 31, { 128, 64, 0 });
    checkPixel(picture, 49, 89, { 128, 64, 0 });
    checkPixel(picture, 28, 60, { 0, 0, 0 });
    checkPixel(picture, 51, 60, { 0, 0, 0 });
    checkPixel(picture, 40, 91, { 0, 0, 0 });
}

BOOST_FIXTURE_TEST_CASE(DrawsWindows, RendererFixture)
{
    SchemeManager::getSingleton().createFromFile("TaharezLook.scheme");
    SchemeManager::getSingleton().createFromFile("WindowsLook.scheme");
    FontManager::getSingleton().createFromFile("DejaVuSans-12.font");

    d_context.initDefaultInputSemantics();
    d_context.setDefaultFont("DejaVuSans-12");
    Window& root = *WindowManager::getSingleton().createWindow("DefaultWindow");
    d_context.setRootWindow(&root);

    const auto create = [](Window& parent, const String& type, const String& name, const Rectf& area, const String& text) -> Window& {
        Window& window = *parent.createChild(type, name);
        window.setArea(cegui_absdim(area.left()), cegui_absdim(area.top()), cegui_absdim(area.getWidth()), cegui_absdim(area.getHeight()));
        window.setText(text);
        return window;
    };

    Window& frame = create(root, "TaharezLook/FrameWindow", "frame", Rectf(20, 20, 380, 280), "Frame");
    create(frame, "TaharezLook/Button", "button", Rectf(10, 10, 130, 50), "Button");
    Window& editbox = create(frame, "TaharezLook/MultiLineEditbox", "editbox", Rectf(10, 60, 310, 180),
        "Some text\nthat has more lines\nthan the box\ncan show\nat once\nso that it scrolls\nmore");

    Window& text = create(root, "TaharezLook/StaticText", "text", Rectf(400, 20, 770, 140),
        "[bg-colour='FF2040FF']Background[bg-colour='00000000'] and [colour='FFFF4040']red[colour='FFFFFFFF'] [underline='true']underlined");

    Window& rotated = create(root, "TaharezLook/FrameWindow", "rotated", Rectf(450, 200, 730, 420), "Rotated");
    rotated.setUsingAutoRenderingSurface(true);
    rotated.setRotation(glm::angleAxis(0.4f, glm::vec3(0.f, 0.f, 1.f)));
    Window& rotatedButton = create(rotated, "WindowsLook/Button", "button", Rectf(20, 40, 170, 80), "In a texture");

    Window& tabs = create(root, "TaharezLook/TabControl", "tabs", Rectf(20, 320, 380, 560), "");
    for (const char* name : { "One", "Two", "Three" })
    {
        Window& page = *tabs.createChild("DefaultWindow", name);
        page.setSize(USize(cegui_reldim(1.f), cegui_reldim(1.f)));
        page.setText(name);
        create(page, "TaharezLook/Checkbox", "checkbox", Rectf(10, 10, 160, 40), name);
    }

    const Picture first = drawWindows();
    first.save("windows1");
    BOOST_CHECK(first.at(200, 30) != (Pixel{ 0, 0, 0 })); // title of the frame
    BOOST_CHECK(first.at(590, 310) != (Pixel{ 0, 0, 0 })); // rotated window
    BOOST_CHECK(first.at(790, 590) == (Pixel{ 0, 0, 0 }));

    d_context.injectMousePosition(70.f, 75.f);
    drawWindows().save("windows2");

    rotated.setRotation(glm::angleAxis(-0.3f, glm::vec3(0.f, 0.f, 1.f)));
    rotatedButton.setText("Changed");
    frame.setText("Changed frame");
    drawWindows().save("windows3");

    root.destroyChild(&text);
    editbox.setText("short");
    tabs.hide();
    const Picture last = drawWindows();
    last.save("windows4");
    BOOST_CHECK(last.at(600, 30) == (Pixel{ 0, 0, 0 })); // destroyed text
    BOOST_CHECK(last.at(200, 450) == (Pixel{ 0, 0, 0 })); // hidden tabs
}

BOOST_AUTO_TEST_SUITE_END()
