#version 450

layout(location = 0) in vec4 exColour;

layout(location = 0) out vec4 out0;

void main()
{
    out0 = exColour;
}
