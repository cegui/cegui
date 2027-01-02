/***********************************************************************
    created:    Thu, 26th June 2014
    author:     Lukas E Meindl
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2014 Paul D Turner & The CEGUI Development Team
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

#ifndef _CeguiOpenGlShaders_
#define _CeguiOpenGlShaders_

namespace CEGUI
{

/*! A string containing a desktop OpenGL 3.2 vertex shader for solid colouring
    of a polygon. */
static const char StandardShaderSolidVertDesktopOpengl3[] = 
"#version 150 core\n"
"uniform mat4 modelViewProjMatrix;\n"
"in vec3 inPosition;\n"
"in vec4 inColour;\n"
"out vec4 exColour;\n"
"void main(void)\n"
"{\n"
    "exColour = inColour;\n"
    "gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

/*! A string containing a desktop OpenGL 3.2 fragment shader for solid colouring
    of a polygon. */
static const char StandardShaderSolidFragDesktopOpengl3[] = 
"#version 150 core\n"
"in vec4 exColour;\n"
"out vec4 out0;\n"
"uniform float alphaFactor;\n"
"void main(void)\n"
"{\n"
    "out0 = exColour;\n"
    "out0.a *= alphaFactor;\n"
"}"
;

/*! A string containing an OpenGL3 vertex shader for polygons that should be
    coloured based on a texture. The fetched texture colour will be multiplied
    by a colour supplied to the shader, resulting in the final colour.
*/
static const char StandardShaderTexturedVertDesktopOpengl3[] = 
"#version 150 core\n"
"uniform mat4 modelViewProjMatrix;\n"
"in vec3 inPosition;\n"
"in vec2 inTexCoord;\n"
"in vec4 inColour;\n"
"out vec2 exTexCoord;\n"
"out vec4 exColour;\n"
"void main(void)\n"
"{\n"
    "exTexCoord = inTexCoord;\n"
    "exColour = inColour;\n"

    "gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

/*! A string containing a desktop OpenGL 3.2 fragment shader for polygons that
    should be coloured based on a texture. The fetched texture colour will be
    multiplied by a colour supplied to the shader, resulting in the final
    colour. */
static const char StandardShaderTexturedFragDesktopOpengl3[] = 
"#version 150 core\n"
"uniform sampler2D texture0;\n"
"in vec2 exTexCoord;\n"
"in vec4 exColour;\n"
"out vec4 out0;\n"
"uniform float alphaFactor;\n"
"void main(void)\n"
"{\n"
    "out0 = texture(texture0, exTexCoord) * exColour;\n"
    "out0.a *= alphaFactor;\n"
"}"
;

/*! Strings containing the desktop OpenGL 3.3 shaders for DefaultShaderType::CurveText, where their data is described.

    They are ported from the reference shaders of the Slug algorithm by Eric Lengyel, https://github.com/EricLengyel/Slug,
    Copyright (c) 2017 Eric Lengyel, MIT License, see doc/SLUG-LICENSE. The glyphs always use the nonzero fill rule, and
    their quads already contain the space for the smooth edge instead of the dilation in the vertex shader. */
static const char CurveTextVertDesktopOpengl3[] =
"#version 330 core\n"
"uniform mat4 modelViewProjMatrix;\n"
"in vec3 inPosition;\n"
"in vec4 inColour;\n"
"in vec2 inTexCoord;\n"
"in vec4 inBanding;\n"
"in uvec2 inGlyph;\n"
"out vec2 exTexCoord;\n"
"out vec4 exColour;\n"
"flat out vec4 exBanding;\n"
"flat out ivec4 exGlyph;\n"
"void main(void)\n"
"{\n"
"    exTexCoord = inTexCoord;\n"
"    exColour = inColour;\n"
"    exBanding = inBanding;\n"
"    exGlyph = ivec4(inGlyph.x & 0xFFFFu, inGlyph.x >> 16u, inGlyph.y & 0xFFFFu, inGlyph.y >> 16u);\n"
"    gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

static const char CurveTextFragDesktopOpengl3[] =
"#version 330 core\n"
"#define CURVE_LOG_TEXTURE_WIDTH 10\n"
"uniform sampler2D texture0;\n"
"uniform usampler2D bandTexture;\n"
"uniform float alphaFactor;\n"
"in vec2 exTexCoord;\n"
"in vec4 exColour;\n"
"flat in vec4 exBanding;\n"
"flat in ivec4 exGlyph;\n"
"out vec4 out0;\n"
// Returns which solutions of a curve relative to the pixel cross the ray (bits 0 and 8), from the signs of its points.
"uint CalcRootCode(float y1, float y2, float y3)\n"
"{\n"
"    uint i1 = floatBitsToUint(y1) >> 31u;\n"
"    uint i2 = floatBitsToUint(y2) >> 30u;\n"
"    uint i3 = floatBitsToUint(y3) >> 29u;\n"
"    uint shift = (i2 & 2u) | (i1 & ~2u);\n"
"    shift = (i3 & 4u) | (shift & ~4u);\n"
"    return (0x2E74u >> shift) & 0x0101u;\n"
"}\n"
// Returns the x coordinates where the curve crosses y = 0.
"vec2 SolveHorizPoly(vec4 p12, vec2 p3)\n"
"{\n"
"    vec2 a = p12.xy - p12.zw * 2.0 + p3;\n"
"    vec2 b = p12.xy - p12.zw;\n"
"    float ra = 1.0 / a.y;\n"
"    float rb = 0.5 / b.y;\n"
"    float d = sqrt(max(b.y * b.y - a.y * p12.y, 0.0));\n"
"    float t1 = (b.y - d) * ra;\n"
"    float t2 = (b.y + d) * ra;\n"
"    if (abs(a.y) < 1.0 / 65536.0) t1 = t2 = p12.y * rb;\n"
"    return vec2((a.x * t1 - b.x * 2.0) * t1 + p12.x, (a.x * t2 - b.x * 2.0) * t2 + p12.x);\n"
"}\n"
// Returns the y coordinates where the curve crosses x = 0.
"vec2 SolveVertPoly(vec4 p12, vec2 p3)\n"
"{\n"
"    vec2 a = p12.xy - p12.zw * 2.0 + p3;\n"
"    vec2 b = p12.xy - p12.zw;\n"
"    float ra = 1.0 / a.x;\n"
"    float rb = 0.5 / b.x;\n"
"    float d = sqrt(max(b.x * b.x - a.x * p12.x, 0.0));\n"
"    float t1 = (b.x - d) * ra;\n"
"    float t2 = (b.x + d) * ra;\n"
"    if (abs(a.x) < 1.0 / 65536.0) t1 = t2 = p12.x * rb;\n"
"    return vec2((a.y * t1 - b.y * 2.0) * t1 + p12.y, (a.y * t2 - b.y * 2.0) * t2 + p12.y);\n"
"}\n"
"ivec2 CalcBandLoc(ivec2 glyphLoc, uint offset)\n"
"{\n"
"    ivec2 bandLoc = ivec2(glyphLoc.x + int(offset), glyphLoc.y);\n"
"    bandLoc.y += bandLoc.x >> CURVE_LOG_TEXTURE_WIDTH;\n"
"    bandLoc.x &= (1 << CURVE_LOG_TEXTURE_WIDTH) - 1;\n"
"    return bandLoc;\n"
"}\n"
"void main(void)\n"
"{\n"
"    vec2 renderCoord = exTexCoord;\n"
"    vec2 pixelsPerUnit = 1.0 / max(fwidth(renderCoord), vec2(1.0 / 65536.0));\n"
"    ivec2 bandMax = exGlyph.zw;\n"
"    ivec2 bandIndex = clamp(ivec2(renderCoord * exBanding.xy + exBanding.zw), ivec2(0), bandMax);\n"
"    ivec2 glyphLoc = exGlyph.xy;\n"
// Ray to the right through the curves of the horizontal band
"    float xcov = 0.0;\n"
"    float xwgt = 0.0;\n"
"    uvec2 hbandData = texelFetch(bandTexture, ivec2(glyphLoc.x + bandIndex.y, glyphLoc.y), 0).xy;\n"
"    ivec2 hbandLoc = CalcBandLoc(glyphLoc, hbandData.y);\n"
"    for (int curveIndex = 0; curveIndex < int(hbandData.x); curveIndex++)\n"
"    {\n"
"        ivec2 curveLoc = ivec2(texelFetch(bandTexture, ivec2(hbandLoc.x + curveIndex, hbandLoc.y), 0).xy);\n"
"        vec4 p12 = texelFetch(texture0, curveLoc, 0) - vec4(renderCoord, renderCoord);\n"
"        vec2 p3 = texelFetch(texture0, ivec2(curveLoc.x + 1, curveLoc.y), 0).xy - renderCoord;\n"
// The other curves end even further to the left because they are sorted.
"        if (max(max(p12.x, p12.z), p3.x) * pixelsPerUnit.x < -0.5) break;\n"
"        uint code = CalcRootCode(p12.y, p12.w, p3.y);\n"
"        if (code != 0u)\n"
"        {\n"
"            vec2 r = SolveHorizPoly(p12, p3) * pixelsPerUnit.x;\n"
"            if ((code & 1u) != 0u)\n"
"            {\n"
"                xcov += clamp(r.x + 0.5, 0.0, 1.0);\n"
"                xwgt = max(xwgt, clamp(1.0 - abs(r.x) * 2.0, 0.0, 1.0));\n"
"            }\n"
"            if (code > 1u)\n"
"            {\n"
"                xcov -= clamp(r.y + 0.5, 0.0, 1.0);\n"
"                xwgt = max(xwgt, clamp(1.0 - abs(r.y) * 2.0, 0.0, 1.0));\n"
"            }\n"
"        }\n"
"    }\n"
// Ray upwards through the curves of the vertical band, whose header is behind those of the horizontal bands
"    float ycov = 0.0;\n"
"    float ywgt = 0.0;\n"
"    uvec2 vbandData = texelFetch(bandTexture, ivec2(glyphLoc.x + bandMax.y + 1 + bandIndex.x, glyphLoc.y), 0).xy;\n"
"    ivec2 vbandLoc = CalcBandLoc(glyphLoc, vbandData.y);\n"
"    for (int curveIndex = 0; curveIndex < int(vbandData.x); curveIndex++)\n"
"    {\n"
"        ivec2 curveLoc = ivec2(texelFetch(bandTexture, ivec2(vbandLoc.x + curveIndex, vbandLoc.y), 0).xy);\n"
"        vec4 p12 = texelFetch(texture0, curveLoc, 0) - vec4(renderCoord, renderCoord);\n"
"        vec2 p3 = texelFetch(texture0, ivec2(curveLoc.x + 1, curveLoc.y), 0).xy - renderCoord;\n"
"        if (max(max(p12.y, p12.w), p3.y) * pixelsPerUnit.y < -0.5) break;\n"
"        uint code = CalcRootCode(p12.x, p12.z, p3.x);\n"
"        if (code != 0u)\n"
"        {\n"
"            vec2 r = SolveVertPoly(p12, p3) * pixelsPerUnit.y;\n"
"            if ((code & 1u) != 0u)\n"
"            {\n"
"                ycov -= clamp(r.x + 0.5, 0.0, 1.0);\n"
"                ywgt = max(ywgt, clamp(1.0 - abs(r.x) * 2.0, 0.0, 1.0));\n"
"            }\n"
"            if (code > 1u)\n"
"            {\n"
"                ycov += clamp(r.y + 0.5, 0.0, 1.0);\n"
"                ywgt = max(ywgt, clamp(1.0 - abs(r.y) * 2.0, 0.0, 1.0));\n"
"            }\n"
"        }\n"
"    }\n"
// Prefer the ray whose crossing is closer to the pixel. The absolute values allow both directions of the contours.
"    float coverage = max(abs(xcov * xwgt + ycov * ywgt) / max(xwgt + ywgt, 1.0 / 65536.0), min(abs(xcov), abs(ycov)));\n"
"    coverage = clamp(coverage, 0.0, 1.0);\n"
"    out0 = vec4(exColour.rgb, exColour.a * coverage * alphaFactor);\n"
"}"
;

/*! A string containing an OpenGL ES 3.0 vertex shader for solid colouring of a
    polygon. */
static const char StandardShaderSolidVertOpenglEs3[] = 
"#version 300 es\n"
"uniform mat4 modelViewProjMatrix;\n"
"in vec3 inPosition;\n"
"in vec4 inColour;\n"
"out vec4 exColour;\n"
"void main(void)\n"
"{\n"
    "exColour = inColour;\n"

    "gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

/*! A string containing an OpenGL ES 3.0 fragment shader for solid colouring of
    a polygon. */
static const char StandardShaderSolidFragOpenglEs3[] = 
"#version 300 es\n"
"precision highp float;\n"
"in vec4 exColour;\n"
"layout(location = 0) out vec4 out0;\n"
"uniform float alphaFactor;\n"
"void main(void)\n"
"{\n"
    "out0 = exColour;\n"
    "out0.a *= alphaFactor;\n"
"}"
;

/*! A string containing an OpenGL ES 3.0 vertex shader for polygons that should
    be coloured based on a texture. The fetched texture colour will be
    multiplied by a colour supplied to the shader, resulting in the final
    colour. */
static const char StandardShaderTexturedVertOpenglEs3[] = 
"#version 300 es\n"
"uniform mat4 modelViewProjMatrix;\n"
"in vec3 inPosition;\n"
"in vec2 inTexCoord;\n"
"in vec4 inColour;\n"
"out vec2 exTexCoord;\n"
"out vec4 exColour;\n"
"void main(void)\n"
"{\n"
    "exTexCoord = inTexCoord;\n"
    "exColour = inColour;\n"

    "gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

/*! A string containing an OpenGL ES 3.0 fragment shader for polygons that
    should be coloured based on a texture. The fetched texture colour will be
    multiplied by a colour supplied to the shader, resulting in the final
    colour. */
static const char StandardShaderTexturedFragOpenglEs3[] = 
"#version 300 es\n"
"precision highp float;\n"
"uniform sampler2D texture0;\n"
"in vec2 exTexCoord;\n"
"in vec4 exColour;\n"
"layout(location = 0) out vec4 out0;\n"
"uniform float alphaFactor;\n"
"void main(void)\n"
"{\n"
    "out0 = texture(texture0, exTexCoord) * exColour;\n"
    "out0.a *= alphaFactor;\n"
"}"
;

/*!  A string containing an OpenGL ES 2.0 vertex shader for solid. */
static const char StandardShaderSolidVertOpenglEs2[] = 
"#version 100\n"
"precision mediump int;\n"
"precision mediump float;\n"
"uniform mat4 modelViewProjMatrix;\n"
"attribute vec3 inPosition;\n"
"attribute vec4 inColour;\n"
"varying vec4 exColour;\n"
"void main(void)\n"
"{\n"
"   exColour = inColour;\n"
"   gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

/*!  A string containing an OpenGL ES 2.0 fragment shader for solid. */
static const char StandardShaderSolidFragOpenglEs2[] = 
"#version 100\n"
"precision mediump int;\n"
"precision mediump float;\n"
"varying vec4 exColour;\n"
"uniform float alphaFactor;\n"
"void main(void)\n"
"{\n"
"     gl_FragColor = exColour;\n"
"     gl_FragColor.a *= alphaFactor;\n"
"}"
;

/*! A string containing an OpenGL ES 2.0 vertex shader for polygons that should
    be coloured based on a texture. */
static const char StandardShaderTexturedVertOpenglEs2[] = 
"#version 100\n"
"precision mediump int;\n"
"precision mediump float;\n"
"uniform mat4 modelViewProjMatrix;\n"
"attribute vec3 inPosition;\n"
"attribute vec2 inTexCoord;\n"
"attribute vec4 inColour;\n"
"varying vec2 exTexCoord;\n"
"varying vec4 exColour;\n"
"void main()\n"
"{\n"
"   exTexCoord = inTexCoord;\n"
"   exColour = inColour;"
"   gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);\n"
"}"
;

/*! A string containing an OpenGL ES 2.0 fragment shader for polygons that
    should be coloured based on a texture. */
static const char StandardShaderTexturedFragOpenglEs2[] = 
"#version 100\n"
"precision mediump int;\n"
"precision mediump float;\n"
"uniform sampler2D texture0;\n"
"varying vec2 exTexCoord;\n"
"varying vec4 exColour;\n"
"uniform float alphaFactor;\n"
"void main(void)\n"
"{\n"
"     gl_FragColor = texture2D(texture0, exTexCoord) * exColour;\n"
"     gl_FragColor.a *= alphaFactor;\n"
"}"
;

}

#endif
