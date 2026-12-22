#version 450

// Keep this layout in sync with Program::bind in Vulkan/Program.cpp.
layout(push_constant) uniform Material
{
    vec4 tint;
} material;

layout(location = 0) in vec3 color;
layout(location = 0) out vec4 pixel;

void main()
{
    pixel = vec4(color, 1.0) * material.tint;
}
