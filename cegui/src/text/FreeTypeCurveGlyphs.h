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
#ifndef _CEGUIFreeTypeCurveGlyphs_h_
#define _CEGUIFreeTypeCurveGlyphs_h_

#include "CEGUI/BitmapImage.h"
#include "CEGUI/SmallVector.h"
#include "CEGUI/Texture.h"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H

#include <cstdint>
#include <memory>
#include <vector>

#include <glm/glm.hpp>

namespace CEGUI
{

/*!
\brief
    Creates the images of glyphs that the renderer draws from their outlines, see FreeTypeFont::setCurveGlyphs().

    The outlines of all glyphs of a font are stored in two textures, whose formats are described in
    DefaultShaderType::CurveText. New glyphs are only appended, so the geometry of the other glyphs stays valid.
*/
class FreeTypeCurveGlyphs
{
public:
    explicit FreeTypeCurveGlyphs(const String& fontName);

    //! Creates an image that should be destroyed before this object, nullptr if the outline is empty or too large.
    std::unique_ptr<BitmapImage> createImage(const String& name, const FT_Outline& outline);

    //! Sends the data of new glyphs to the textures, should be called before the glyphs are drawn.
    void upload();

    Texture& getCurveTexture() const { return *d_curves.d_texture; }
    Texture& getBandTexture() const { return *d_bands.d_texture; }

private:
    //! Width of both textures in texels, has to match CURVE_LOG_TEXTURE_WIDTH in the shader
    static constexpr uint32_t TextureWidth = 1024;

    struct QuadraticCurve
    {
        glm::vec2 d_start, d_control, d_end;
    };

    //! The contours of a glyph as quadratic curves in pixels, y points up
    struct Outline
    {
        void addCurve(const glm::vec2& control, const glm::vec2& end);

        // Callbacks of FT_Outline_Decompose(), user is the Outline
        static int moveTo(const FT_Vector* to, void* user);
        static int lineTo(const FT_Vector* to, void* user);
        static int conicTo(const FT_Vector* control, const FT_Vector* to, void* user);
        static int cubicTo(const FT_Vector* control1, const FT_Vector* control2, const FT_Vector* to, void* user);

        SmallVector<QuadraticCurve, 64> d_curves;
        //! Index of the first curve of every contour
        SmallVector<size_t, 8> d_contours;
        glm::vec2 d_position{ 0.f, 0.f };
    };

    //! Position of a texel as x | y << 16, which is also the format in the vertices
    using TexelLocation = std::uint32_t;
    using TexelLocations = SmallVector<TexelLocation, 64>;
    //! Lowest and highest coordinate of a curve on one axis
    using Extents = SmallVector<glm::vec2, 64>;

    struct TextureDeleter
    {
        void operator()(Texture* texture) const;
    };

    //! A texture and its data in memory. Texels are counted row by row.
    template <typename Value, uint32_t ValuesPerTexel>
    struct DataTexture
    {
        //! Adds rows until this texel exists, returns false if there would be too many.
        bool reserve(uint32_t texel, uint32_t maxRows);
        Value* getTexel(uint32_t texel) { return d_data.data() + static_cast<size_t>(texel) * ValuesPerTexel; }
        void upload(Texture::PixelFormat format);

        std::unique_ptr<Texture, TextureDeleter> d_texture;
        std::vector<Value> d_data;
        //! Current rows of the texture, 0 before the first upload
        uint32_t d_rows = 0;
        //! The first unused texel
        uint32_t d_next = 0;
        //! The first texel that is not in the texture
        uint32_t d_uploaded = 0;
    };

    static TexelLocation getLocation(uint32_t texel) { return (texel % TextureWidth) | ((texel / TextureWidth) << 16); }
    static uint32_t getNextRow(uint32_t texel) { return (texel / TextureWidth + 1) * TextureWidth; }

    //! Stores the curves and adds their locations to the list, returns false if the texture is full.
    bool addCurves(const Outline& outline, TexelLocations& locations);
    void writeCurveTexel(uint32_t texel, const glm::vec2& first, const glm::vec2& second);

    //! Stores the bands that split the glyph along both axes, returns false if there are too many curves.
    bool addBands(const TexelLocations& curves, const Extents& xExtents, const Extents& yExtents,
        const glm::vec2& low, const glm::vec2& high, const glm::uvec2& bandCount, uint32_t& firstHeader);

    //! Highest number of rows of both textures
    uint32_t d_maxRows;
    DataTexture<float, 4> d_curves;
    DataTexture<std::uint16_t, 2> d_bands;
};

}

#endif
