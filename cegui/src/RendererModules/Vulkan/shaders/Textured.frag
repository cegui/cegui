#version 450

layout(set = 0, binding = 0) uniform sampler2D texture0;

layout(location = 0) in vec4 exColour;
layout(location = 1) in vec2 exTexCoord;

layout(location = 0) out vec4 out0;

void main()
{
    out0 = texture(texture0, exTexCoord) * exColour;
}
