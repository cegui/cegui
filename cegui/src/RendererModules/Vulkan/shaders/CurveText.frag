#version 450

// Port of the reference shader of the Slug algorithm by Eric Lengyel, https://github.com/EricLengyel/Slug,
// Copyright (c) 2017 Eric Lengyel, MIT License, see doc/SLUG-LICENSE.
// See DefaultShaderType::CurveText for the description of the data

#define CURVE_LOG_TEXTURE_WIDTH 10

layout(set = 0, binding = 0) uniform sampler2D texture0;
layout(set = 1, binding = 0) uniform usampler2D bandTexture;

layout(location = 0) in vec4 exColour;
layout(location = 1) in vec2 exTexCoord;
layout(location = 2) flat in vec4 exBanding;
layout(location = 3) flat in ivec4 exGlyph;

layout(location = 0) out vec4 out0;

// Returns which solutions of a curve relative to the pixel cross the ray (bits 0 and 8), from the signs of its points.
uint CalcRootCode(float y1, float y2, float y3)
{
    uint i1 = floatBitsToUint(y1) >> 31u;
    uint i2 = floatBitsToUint(y2) >> 30u;
    uint i3 = floatBitsToUint(y3) >> 29u;
    uint shift = (i2 & 2u) | (i1 & ~2u);
    shift = (i3 & 4u) | (shift & ~4u);
    return (0x2E74u >> shift) & 0x0101u;
}

// Returns the x coordinates where the curve crosses y = 0.
vec2 SolveHorizPoly(vec4 p12, vec2 p3)
{
    vec2 a = p12.xy - p12.zw * 2.0 + p3;
    vec2 b = p12.xy - p12.zw;
    float ra = 1.0 / a.y;
    float rb = 0.5 / b.y;
    float d = sqrt(max(b.y * b.y - a.y * p12.y, 0.0));
    float t1 = (b.y - d) * ra;
    float t2 = (b.y + d) * ra;
    if (abs(a.y) < 1.0 / 65536.0) t1 = t2 = p12.y * rb;
    return vec2((a.x * t1 - b.x * 2.0) * t1 + p12.x, (a.x * t2 - b.x * 2.0) * t2 + p12.x);
}

// Returns the y coordinates where the curve crosses x = 0.
vec2 SolveVertPoly(vec4 p12, vec2 p3)
{
    vec2 a = p12.xy - p12.zw * 2.0 + p3;
    vec2 b = p12.xy - p12.zw;
    float ra = 1.0 / a.x;
    float rb = 0.5 / b.x;
    float d = sqrt(max(b.x * b.x - a.x * p12.x, 0.0));
    float t1 = (b.x - d) * ra;
    float t2 = (b.x + d) * ra;
    if (abs(a.x) < 1.0 / 65536.0) t1 = t2 = p12.x * rb;
    return vec2((a.y * t1 - b.y * 2.0) * t1 + p12.y, (a.y * t2 - b.y * 2.0) * t2 + p12.y);
}

ivec2 CalcBandLoc(ivec2 glyphLoc, uint offset)
{
    ivec2 bandLoc = ivec2(glyphLoc.x + int(offset), glyphLoc.y);
    bandLoc.y += bandLoc.x >> CURVE_LOG_TEXTURE_WIDTH;
    bandLoc.x &= (1 << CURVE_LOG_TEXTURE_WIDTH) - 1;
    return bandLoc;
}

void main()
{
    vec2 renderCoord = exTexCoord;
    vec2 pixelsPerUnit = 1.0 / max(fwidth(renderCoord), vec2(1.0 / 65536.0));
    ivec2 bandMax = exGlyph.zw;
    ivec2 bandIndex = clamp(ivec2(renderCoord * exBanding.xy + exBanding.zw), ivec2(0), bandMax);
    ivec2 glyphLoc = exGlyph.xy;
    // Ray to the right through the curves of the horizontal band
    float xcov = 0.0;
    float xwgt = 0.0;
    uvec2 hbandData = texelFetch(bandTexture, ivec2(glyphLoc.x + bandIndex.y, glyphLoc.y), 0).xy;
    ivec2 hbandLoc = CalcBandLoc(glyphLoc, hbandData.y);
    for (int curveIndex = 0; curveIndex < int(hbandData.x); curveIndex++)
    {
        ivec2 curveLoc = ivec2(texelFetch(bandTexture, ivec2(hbandLoc.x + curveIndex, hbandLoc.y), 0).xy);
        vec4 p12 = texelFetch(texture0, curveLoc, 0) - vec4(renderCoord, renderCoord);
        vec2 p3 = texelFetch(texture0, ivec2(curveLoc.x + 1, curveLoc.y), 0).xy - renderCoord;
        // The other curves end even further to the left because they are sorted.
        if (max(max(p12.x, p12.z), p3.x) * pixelsPerUnit.x < -0.5) break;
        uint code = CalcRootCode(p12.y, p12.w, p3.y);
        if (code != 0u)
        {
            vec2 r = SolveHorizPoly(p12, p3) * pixelsPerUnit.x;
            if ((code & 1u) != 0u)
            {
                xcov += clamp(r.x + 0.5, 0.0, 1.0);
                xwgt = max(xwgt, clamp(1.0 - abs(r.x) * 2.0, 0.0, 1.0));
            }
            if (code > 1u)
            {
                xcov -= clamp(r.y + 0.5, 0.0, 1.0);
                xwgt = max(xwgt, clamp(1.0 - abs(r.y) * 2.0, 0.0, 1.0));
            }
        }
    }
    // Ray upwards through the curves of the vertical band, whose header is behind those of the horizontal bands
    float ycov = 0.0;
    float ywgt = 0.0;
    uvec2 vbandData = texelFetch(bandTexture, ivec2(glyphLoc.x + bandMax.y + 1 + bandIndex.x, glyphLoc.y), 0).xy;
    ivec2 vbandLoc = CalcBandLoc(glyphLoc, vbandData.y);
    for (int curveIndex = 0; curveIndex < int(vbandData.x); curveIndex++)
    {
        ivec2 curveLoc = ivec2(texelFetch(bandTexture, ivec2(vbandLoc.x + curveIndex, vbandLoc.y), 0).xy);
        vec4 p12 = texelFetch(texture0, curveLoc, 0) - vec4(renderCoord, renderCoord);
        vec2 p3 = texelFetch(texture0, ivec2(curveLoc.x + 1, curveLoc.y), 0).xy - renderCoord;
        if (max(max(p12.y, p12.w), p3.y) * pixelsPerUnit.y < -0.5) break;
        uint code = CalcRootCode(p12.x, p12.z, p3.x);
        if (code != 0u)
        {
            vec2 r = SolveVertPoly(p12, p3) * pixelsPerUnit.y;
            if ((code & 1u) != 0u)
            {
                ycov -= clamp(r.x + 0.5, 0.0, 1.0);
                ywgt = max(ywgt, clamp(1.0 - abs(r.x) * 2.0, 0.0, 1.0));
            }
            if (code > 1u)
            {
                ycov += clamp(r.y + 0.5, 0.0, 1.0);
                ywgt = max(ywgt, clamp(1.0 - abs(r.y) * 2.0, 0.0, 1.0));
            }
        }
    }
    // Prefer the ray whose crossing is closer to the pixel. The absolute values allow both directions of the contours.
    float coverage = max(abs(xcov * xwgt + ycov * ywgt) / max(xwgt + ywgt, 1.0 / 65536.0), min(abs(xcov), abs(ycov)));
    coverage = clamp(coverage, 0.0, 1.0);
    out0 = vec4(exColour.rgb, exColour.a * coverage);
}
