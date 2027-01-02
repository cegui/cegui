#version 450

// See DefaultShaderType::CurveText for the description of the data

layout(push_constant) uniform Parameters
{
    mat4 modelViewProjMatrix;
    float alphaFactor;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColour;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec4 inBanding;
layout(location = 4) in uvec2 inGlyph;

layout(location = 0) out vec4 exColour;
layout(location = 1) out vec2 exTexCoord;
layout(location = 2) flat out vec4 exBanding;
layout(location = 3) flat out ivec4 exGlyph;

void main()
{
    exColour = vec4(inColour.rgb, inColour.a * alphaFactor);
    exTexCoord = inTexCoord;
    exBanding = inBanding;
    exGlyph = ivec4(inGlyph.x & 0xFFFFu, inGlyph.x >> 16u, inGlyph.y & 0xFFFFu, inGlyph.y >> 16u);
    gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);
}
