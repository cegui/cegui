#version 450

layout(push_constant) uniform Parameters
{
    mat4 modelViewProjMatrix;
    float alphaFactor;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColour;
layout(location = 2) in vec2 inTexCoord;

layout(location = 0) out vec4 exColour;
layout(location = 1) out vec2 exTexCoord;

void main()
{
    exColour = vec4(inColour.rgb, inColour.a * alphaFactor);
    exTexCoord = inTexCoord;
    gl_Position = modelViewProjMatrix * vec4(inPosition, 1.0);
}
