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
#include "FreeTypeCurveGlyphs.h"

#include "CEGUI/GeometryBuffer.h"
#include "CEGUI/RenderMaterial.h"
#include "CEGUI/Renderer.h"
#include "CEGUI/System.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

namespace CEGUI
{

namespace
{
//! Factor that converts FreeType lengths to pixels because FreeType stores them in 1/64 pixel
constexpr float FixedPointToPixels = 1.f / 64.f;
//! Locations in the textures have 16 bits, more rows than this are never useful.
constexpr uint32_t MaxRows = 16384;
constexpr uint32_t InitialRows = 8;
//! Highest number of bands along one axis of a glyph
constexpr uint32_t MaxBands = 16;
//! Overlap of neighbouring bands in pixels, so that curves on the border are in both
constexpr float BandOverlap = 1.f / 64.f;
//! Largest distance in pixels between a cubic curve and the quadratic curves that replace it
constexpr float CubicTolerance = 1.f / 128.f;
//! Space around the glyph in pixels for the smooth edge, which is outside of the outline
constexpr float Padding = 1.f;

//! Vertex with the attributes of VertexLayout::CurveText
struct CurveVertex
{
    glm::vec3 d_position;
    glm::vec4 d_colour;
    glm::vec2 d_glyphPosition;
    glm::vec4 d_banding;
    glm::uvec2 d_glyph;
};
static_assert(sizeof(CurveVertex) == 15 * sizeof(float));

//----------------------------------------------------------------------------//
glm::vec2 toPixels(const FT_Vector& position)
{
    return glm::vec2(static_cast<float>(position.x), static_cast<float>(position.y)) * FixedPointToPixels;
}

//----------------------------------------------------------------------------//
//! Returns the number of bands with the lowest average number of curves per band, because every pixel tests all curves of its band.
uint32_t chooseBandCount(const SmallVector<glm::vec2, 64>& extents, float low, float high)
{
    // Every band also costs memory and a header
    constexpr float costPerBand = 0.1f;

    uint32_t best = 1;
    float bestCost = std::numeric_limits<float>::max();
    for (uint32_t count = 1; count <= MaxBands; ++count)
    {
        const float bandSize = (high - low) / static_cast<float>(count);
        const auto getBand = [&](float position)
        {
            return bandSize > 0.f ? std::clamp(static_cast<int>((position - low) / bandSize), 0, static_cast<int>(count) - 1) : 0;
        };

        int curveCount = 0;
        for (const glm::vec2& extent : extents)
            if (extent.x != extent.y)
                curveCount += getBand(extent.y + BandOverlap) - getBand(extent.x - BandOverlap) + 1;

        const float cost = static_cast<float>(curveCount) / static_cast<float>(count) + costPerBand * static_cast<float>(count);
        if (cost < bestCost)
        {
            best = count;
            bestCost = cost;
        }
    }
    return best;
}

//----------------------------------------------------------------------------//
/*!
    Glyph whose size and offset are those of the bitmap glyph, so the layout of a text does not depend on how it is drawn.
    Glyph positions are in pixels of the font size from the pen position, y points up.
*/
class CurveGlyphImage final : public BitmapImage
{
public:
    CurveGlyphImage(const String& name, FreeTypeCurveGlyphs& glyphs, const glm::vec2& low, const glm::vec2& high,
        const glm::vec4& banding, const glm::uvec2& glyph) :
        BitmapImage(name, &glyphs.getCurveTexture(), Rectf(glm::vec2(0.f, 0.f), Sizef(high.x - low.x, high.y - low.y)),
            glm::vec2(low.x, -high.y), AutoScaledMode::Disabled, Sizef(640.f, 480.f)),
        d_glyphs(glyphs),
        d_low(low),
        d_high(high),
        d_banding(banding),
        d_glyph(glyph)
    {
    }

    void createRenderGeometry(std::vector<GeometryBuffer*>& out, const ImageRenderSettings& renderSettings,
        size_t canCombineFromIdx) const override
    {
        const Rectf& dest = renderSettings.d_destArea;
        if (dest.empty())
            return;

        // Round only the pen position because hinting has already aligned the outline to the pixels relative to it.
        const glm::vec2 pen = renderSettings.d_alignToPixels ? glm::round(dest.getPosition()) : dest.getPosition();
        // Screen pixels per glyph pixel, negative for y because it points down on the screen
        const glm::vec2 scale(dest.getWidth() / (d_high.x - d_low.x), -dest.getHeight() / (d_high.y - d_low.y));

        Rectf area(pen + glm::vec2(d_low.x, d_high.y) * scale - Padding, pen + glm::vec2(d_high.x, d_low.y) * scale + Padding);
        if (renderSettings.d_clipArea)
            area.intersect(*renderSettings.d_clipArea);
        if (area.empty())
            return;

        d_glyphs.upload();

        const auto createVertex = [&](float x, float y, const Colour& colour)
        {
            const glm::vec2 position(x, y);
            return CurveVertex{ glm::vec3(position, 0.f), glm::vec4(colour.getRed(), colour.getGreen(), colour.getBlue(), colour.getAlpha()),
                (position - pen) / scale, d_banding, d_glyph };
        };
        const ColourRect& colours = renderSettings.d_multiplyColours;
        const CurveVertex topLeft = createVertex(area.left(), area.top(), colours.d_top_left);
        const CurveVertex bottomLeft = createVertex(area.left(), area.bottom(), colours.d_bottom_left);
        const CurveVertex bottomRight = createVertex(area.right(), area.bottom(), colours.d_bottom_right);
        const CurveVertex topRight = createVertex(area.right(), area.top(), colours.d_top_right);
        const CurveVertex vertices[] = { topLeft, bottomLeft, bottomRight, topRight, topLeft, bottomRight };

        getGeometryBuffer(out, renderSettings, canCombineFromIdx).appendGeometry(
            reinterpret_cast<const float*>(vertices), std::size(vertices) * (sizeof(CurveVertex) / sizeof(float)));
    }

private:
    //! Returns the last buffer if it can also draw this glyph, otherwise adds a new one.
    GeometryBuffer& getGeometryBuffer(std::vector<GeometryBuffer*>& out, const ImageRenderSettings& renderSettings, size_t canCombineFromIdx) const
    {
        if (canCombineFromIdx < out.size())
        {
            GeometryBuffer& last = *out.back();
            const bool hasSameClipping = renderSettings.d_clipArea ?
                (last.isClippingActive() && last.getClippingRegion() == *renderSettings.d_clipArea) :
                !last.isClippingActive();
            // Only buffers of this font have its curve texture as the main texture
            if (hasSameClipping && last.getMainTexture() == d_texture && last.getAlpha() == renderSettings.d_alpha)
                return last;
        }

        GeometryBuffer& buffer = System::getSingleton().getRenderer()->createGeometryBufferCurveText(
            d_glyphs.getCurveTexture(), d_glyphs.getBandTexture());
        buffer.setClippingActive(!!renderSettings.d_clipArea);
        if (renderSettings.d_clipArea)
            buffer.setClippingRegion(*renderSettings.d_clipArea);
        buffer.setAlpha(renderSettings.d_alpha);
        out.push_back(&buffer);
        return buffer;
    }

    //! Belongs to the font, which destroys its images first
    FreeTypeCurveGlyphs& d_glyphs;
    //! Corners of the glyph in whole pixels
    glm::vec2 d_low;
    glm::vec2 d_high;
    //! Scale (xy) and offset (zw) that turn a glyph position into the index of its band
    glm::vec4 d_banding;
    //! Location of the first band header (x) and index of the last vertical and horizontal band (y)
    glm::uvec2 d_glyph;
};

}

//----------------------------------------------------------------------------//
void FreeTypeCurveGlyphs::Outline::addCurve(const glm::vec2& control, const glm::vec2& end)
{
    if (d_position == control && control == end)
        return;

    d_curves.push_back({ d_position, control, end });
    d_position = end;
}

//----------------------------------------------------------------------------//
int FreeTypeCurveGlyphs::Outline::moveTo(const FT_Vector* to, void* user)
{
    Outline& outline = *static_cast<Outline*>(user);
    outline.d_contours.push_back(outline.d_curves.size());
    outline.d_position = toPixels(*to);
    return 0;
}

//----------------------------------------------------------------------------//
int FreeTypeCurveGlyphs::Outline::lineTo(const FT_Vector* to, void* user)
{
    // The Slug algorithm recommends the end as the control point of a straight line
    const glm::vec2 end = toPixels(*to);
    static_cast<Outline*>(user)->addCurve(end, end);
    return 0;
}

//----------------------------------------------------------------------------//
int FreeTypeCurveGlyphs::Outline::conicTo(const FT_Vector* control, const FT_Vector* to, void* user)
{
    static_cast<Outline*>(user)->addCurve(toPixels(*control), toPixels(*to));
    return 0;
}

//----------------------------------------------------------------------------//
int FreeTypeCurveGlyphs::Outline::cubicTo(const FT_Vector* control1, const FT_Vector* control2, const FT_Vector* to, void* user)
{
    Outline& outline = *static_cast<Outline*>(user);
    const glm::vec2 p0 = outline.d_position;
    const glm::vec2 p1 = toPixels(*control1);
    const glm::vec2 p2 = toPixels(*control2);
    const glm::vec2 p3 = toPixels(*to);

    // The distance to the best quadratic curve falls with the cube of the number of parts
    const float distance = glm::length(p3 - 3.f * p2 + 3.f * p1 - p0) * (std::sqrt(3.f) / 36.f);
    const int partCount = std::clamp(static_cast<int>(std::ceil(std::cbrt(distance / CubicTolerance))), 1, 16);

    const auto getPosition = [&](float t)
    {
        const float s = 1.f - t;
        return s * s * s * p0 + 3.f * s * s * t * p1 + 3.f * s * t * t * p2 + t * t * t * p3;
    };
    const auto getTangent = [&](float t)
    {
        const float s = 1.f - t;
        return 3.f * s * s * (p1 - p0) + 6.f * s * t * (p2 - p1) + 3.f * t * t * (p3 - p2);
    };

    const float partSize = 1.f / static_cast<float>(partCount);
    for (int i = 0; i < partCount; ++i)
    {
        const float t0 = static_cast<float>(i) * partSize;
        const float t1 = static_cast<float>(i + 1) * partSize;
        const glm::vec2 start = outline.d_position;
        const glm::vec2 end = (i + 1 == partCount) ? p3 : getPosition(t1);
        // Control points of this part as a cubic curve, their average replaces them
        const glm::vec2 partControl1 = start + partSize / 3.f * getTangent(t0);
        const glm::vec2 partControl2 = end - partSize / 3.f * getTangent(t1);
        outline.addCurve((3.f * (partControl1 + partControl2) - start - end) * 0.25f, end);
    }
    return 0;
}

//----------------------------------------------------------------------------//
void FreeTypeCurveGlyphs::TextureDeleter::operator()(Texture* texture) const
{
    System::getSingleton().getRenderer()->destroyTexture(*texture);
}

//----------------------------------------------------------------------------//
template <typename Value, uint32_t ValuesPerTexel>
bool FreeTypeCurveGlyphs::DataTexture<Value, ValuesPerTexel>::reserve(uint32_t texel, uint32_t maxRows)
{
    const uint32_t neededRows = texel / TextureWidth + 1;
    if (neededRows > maxRows)
        return false;

    constexpr size_t valuesPerRow = static_cast<size_t>(TextureWidth) * ValuesPerTexel;
    const auto rows = static_cast<uint32_t>(d_data.size() / valuesPerRow);
    if (neededRows > rows)
        d_data.resize(std::min(std::max({ neededRows, rows * 2, InitialRows }), maxRows) * valuesPerRow);
    return true;
}

//----------------------------------------------------------------------------//
template <typename Value, uint32_t ValuesPerTexel>
void FreeTypeCurveGlyphs::DataTexture<Value, ValuesPerTexel>::upload(Texture::PixelFormat format)
{
    if (d_uploaded == d_next)
        return;

    const auto rows = static_cast<uint32_t>(d_data.size() / (static_cast<size_t>(TextureWidth) * ValuesPerTexel));
    if (rows != d_rows)
    {
        d_texture->loadFromMemory(d_data.data(), Sizef(static_cast<float>(TextureWidth), static_cast<float>(rows)), format);
        d_rows = rows;
    }
    else
    {
        // Only the new texels if they are in one row, otherwise all rows that contain new texels
        const uint32_t firstRow = d_uploaded / TextureWidth;
        const uint32_t lastRow = (d_next - 1) / TextureWidth;
        const uint32_t left = (firstRow == lastRow) ? d_uploaded % TextureWidth : 0;
        const uint32_t right = (firstRow == lastRow) ? (d_next - 1) % TextureWidth + 1 : TextureWidth;
        d_texture->blitFromMemory(getTexel(firstRow * TextureWidth + left), Rectf(static_cast<float>(left),
            static_cast<float>(firstRow), static_cast<float>(right), static_cast<float>(lastRow + 1)));
    }
    d_uploaded = d_next;
}

//----------------------------------------------------------------------------//
FreeTypeCurveGlyphs::FreeTypeCurveGlyphs(const String& fontName)
{
    Renderer& renderer = *System::getSingleton().getRenderer();
    d_maxRows = std::min(MaxRows, static_cast<uint32_t>(renderer.getMaxTextureSize()));

    const Sizef size(static_cast<float>(TextureWidth), 1.f);
    d_curves.d_texture.reset(&renderer.createTexture(fontName + "_glyph_curves", size));
    d_bands.d_texture.reset(&renderer.createTexture(fontName + "_glyph_bands", size));
}

//----------------------------------------------------------------------------//
void FreeTypeCurveGlyphs::upload()
{
    d_curves.upload(Texture::PixelFormat::Rgba32F);
    d_bands.upload(Texture::PixelFormat::Rg16UI);
}

//----------------------------------------------------------------------------//
std::unique_ptr<BitmapImage> FreeTypeCurveGlyphs::createImage(const String& name, const FT_Outline& ftOutline)
{
    Outline outline;
    const FT_Outline_Funcs callbacks{ &Outline::moveTo, &Outline::lineTo, &Outline::conicTo, &Outline::cubicTo, 0, 0 };
    if (FT_Outline_Decompose(const_cast<FT_Outline*>(&ftOutline), &callbacks, &outline) || outline.d_curves.empty())
        return nullptr;

    // The box of the bitmap glyph, which contains all control points and is rounded to whole pixels
    FT_BBox box;
    FT_Outline_Get_CBox(&ftOutline, &box);
    const glm::vec2 boxLow = glm::floor(toPixels({ box.xMin, box.yMin }));
    const glm::vec2 boxHigh = glm::ceil(toPixels({ box.xMax, box.yMax }));
    if (boxLow.x >= boxHigh.x || boxLow.y >= boxHigh.y)
        return nullptr;

    Extents xExtents, yExtents;
    glm::vec2 low(std::numeric_limits<float>::max());
    glm::vec2 high(std::numeric_limits<float>::lowest());
    for (const QuadraticCurve& curve : outline.d_curves)
    {
        const glm::vec2 curveLow = glm::min(glm::min(curve.d_start, curve.d_control), curve.d_end);
        const glm::vec2 curveHigh = glm::max(glm::max(curve.d_start, curve.d_control), curve.d_end);
        xExtents.emplace_back(curveLow.x, curveHigh.x);
        yExtents.emplace_back(curveLow.y, curveHigh.y);
        low = glm::min(low, curveLow);
        high = glm::max(high, curveHigh);
    }

    const uint32_t oldCurveEnd = d_curves.d_next;
    const glm::uvec2 bandCount(chooseBandCount(xExtents, low.x, high.x), chooseBandCount(yExtents, low.y, high.y));
    TexelLocations curveLocations;
    uint32_t firstHeader = 0;
    if (!addCurves(outline, curveLocations) || !addBands(curveLocations, xExtents, yExtents, low, high, bandCount, firstHeader))
    {
        d_curves.d_next = oldCurveEnd;
        return nullptr;
    }

    const glm::vec2 size = high - low;
    const glm::vec2 bandScale(size.x > 0.f ? static_cast<float>(bandCount.x) / size.x : 0.f,
        size.y > 0.f ? static_cast<float>(bandCount.y) / size.y : 0.f);
    return std::make_unique<CurveGlyphImage>(name, *this, boxLow, boxHigh, glm::vec4(bandScale, -low * bandScale),
        glm::uvec2(getLocation(firstHeader), (bandCount.x - 1) | ((bandCount.y - 1) << 16)));
}

//----------------------------------------------------------------------------//
void FreeTypeCurveGlyphs::writeCurveTexel(uint32_t texel, const glm::vec2& first, const glm::vec2& second)
{
    float* values = d_curves.getTexel(texel);
    values[0] = first.x;
    values[1] = first.y;
    values[2] = second.x;
    values[3] = second.y;
}

//----------------------------------------------------------------------------//
bool FreeTypeCurveGlyphs::addCurves(const Outline& outline, TexelLocations& locations)
{
    uint32_t next = d_curves.d_next;
    size_t contour = 0;
    for (size_t i = 0; i < outline.d_curves.size(); ++i)
    {
        bool isNewContour = false;
        for (; contour < outline.d_contours.size() && outline.d_contours[contour] <= i; ++contour)
            isNewContour = true;

        // A curve starts in the texel with the end of the previous one, unless its two texels would be in different rows
        uint32_t start = (isNewContour || i == 0) ? next : next - 1;
        if (start % TextureWidth == TextureWidth - 1)
            start = getNextRow(start);
        if (!d_curves.reserve(start + 1, d_maxRows))
            return false;

        const QuadraticCurve& curve = outline.d_curves[i];
        writeCurveTexel(start, curve.d_start, curve.d_control);
        writeCurveTexel(start + 1, curve.d_end, glm::vec2(0.f, 0.f));
        locations.push_back(getLocation(start));
        next = start + 2;
    }

    d_curves.d_next = next;
    return true;
}

//----------------------------------------------------------------------------//
bool FreeTypeCurveGlyphs::addBands(const TexelLocations& curves, const Extents& xExtents, const Extents& yExtents,
    const glm::vec2& low, const glm::vec2& high, const glm::uvec2& bandCount, uint32_t& firstHeader)
{
    // The shader expects all headers of a glyph in one row, and also all curves of a band
    const uint32_t headerCount = bandCount.x + bandCount.y;
    firstHeader = d_bands.d_next;
    if (firstHeader % TextureWidth + headerCount > TextureWidth)
        firstHeader = getNextRow(firstHeader);

    uint32_t header = firstHeader;
    uint32_t next = firstHeader + headerCount;
    if (!d_bands.reserve(next, d_maxRows))
        return false;

    std::vector<uint32_t> band, previousBand;
    for (const bool isHorizontal : { true, false })
    {
        // A horizontal band is a range of y whose pixels look for curves to their right, a vertical one looks up
        const Extents& bandExtents = isHorizontal ? yExtents : xExtents;
        const Extents& rayExtents = isHorizontal ? xExtents : yExtents;
        const uint32_t count = isHorizontal ? bandCount.y : bandCount.x;
        const float bandsLow = isHorizontal ? low.y : low.x;
        const float bandSize = ((isHorizontal ? high.y : high.x) - bandsLow) / static_cast<float>(count);

        uint32_t offset = 0;
        for (uint32_t i = 0; i < count; ++i, ++header)
        {
            const float bandLow = bandsLow + static_cast<float>(i) * bandSize - BandOverlap;
            const float bandHigh = bandsLow + static_cast<float>(i + 1) * bandSize + BandOverlap;
            band.clear();
            for (uint32_t curve = 0; curve < curves.size(); ++curve)
            {
                // Skip lines parallel to the band because no pixel crosses them
                const glm::vec2& extent = bandExtents[curve];
                if (extent.x != extent.y && extent.y >= bandLow && extent.x <= bandHigh)
                    band.push_back(curve);
            }
            // The shader stops at the first curve that ends before the pixel
            std::sort(band.begin(), band.end(), [&](uint32_t a, uint32_t b) { return rayExtents[a].y > rayExtents[b].y; });

            // Neighbours with the same curves share them
            if (i == 0 || band != previousBand)
            {
                const auto bandCurveCount = static_cast<uint32_t>(band.size());
                if (next % TextureWidth + bandCurveCount > TextureWidth)
                    next = getNextRow(next);
                offset = next - firstHeader;
                if (bandCurveCount > TextureWidth || offset > std::numeric_limits<std::uint16_t>::max() ||
                    !d_bands.reserve(next + bandCurveCount, d_maxRows))
                    return false;

                for (const uint32_t curve : band)
                {
                    std::uint16_t* const values = d_bands.getTexel(next++);
                    values[0] = static_cast<std::uint16_t>(curves[curve] & 0xFFFF);
                    values[1] = static_cast<std::uint16_t>(curves[curve] >> 16);
                }
                std::swap(band, previousBand);
            }

            std::uint16_t* const values = d_bands.getTexel(header);
            values[0] = static_cast<std::uint16_t>(previousBand.size());
            values[1] = static_cast<std::uint16_t>(offset);
        }
    }

    d_bands.d_next = next;
    return true;
}

}
